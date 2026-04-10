#include "mesh.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <cstdlib>
#include <utility>
#include <sstream>

std::atomic<long long> Mesh::sBBoxTests{0};
std::atomic<long long> Mesh::sTriangleTests{0};
std::atomic<long long> Mesh::sMeshQueries{0};
std::atomic<long long> Mesh::sBuildMicros{0};
std::atomic<long long> Mesh::sMeshesBuilt{0};
std::atomic<long long> Mesh::sTrianglesLoaded{0};

namespace {
Vector3f vecMin(const Vector3f &a, const Vector3f &b) {
    return Vector3f(std::min(a[0], b[0]), std::min(a[1], b[1]), std::min(a[2], b[2]));
}

Vector3f vecMax(const Vector3f &a, const Vector3f &b) {
    return Vector3f(std::max(a[0], b[0]), std::max(a[1], b[1]), std::max(a[2], b[2]));
}

bool intersectAABB(const Vector3f &boundsMin, const Vector3f &boundsMax, const Ray &r, float tmin, float tmax, float &tEnter) {
    float nearT = tmin;
    float farT = tmax;
    for (int axis = 0; axis < 3; ++axis) {
        float origin = r.getOrigin()[axis];
        float direction = r.getDirection()[axis];
        if (fabs(direction) < 1e-8f) {
            if (origin < boundsMin[axis] || origin > boundsMax[axis]) {
                return false;
            }
            continue;
        }

        float invDir = 1.0f / direction;
        float t0 = (boundsMin[axis] - origin) * invDir;
        float t1 = (boundsMax[axis] - origin) * invDir;
        if (t0 > t1) {
            std::swap(t0, t1);
        }
        nearT = std::max(nearT, t0);
        farT = std::min(farT, t1);
        if (nearT > farT) {
            return false;
        }
    }

    tEnter = nearT;
    return true;
}
} // namespace

bool Mesh::intersect(const Ray &r, Hit &h, float tmin) {
    if (statsEnabled()) {
        sMeshQueries.fetch_add(1, std::memory_order_relaxed);
    }
    if (bvhEnabled && root >= 0) {
        return intersectBVH(r, h, tmin);
    }
    return intersectBruteForce(r, h, tmin);
}

bool Mesh::intersectBruteForce(const Ray &r, Hit &h, float tmin) const {
    bool result = false;
    for (int triId = 0; triId < (int) t.size(); ++triId) {
        result |= intersectTriangle(triId, r, h, tmin);
    }
    return result;
}

bool Mesh::intersectBVH(const Ray &r, Hit &h, float tmin) const {
    struct StackEntry {
        int nodeId;
        float nearT;
    };

    bool result = false;
    std::vector<StackEntry> stack;
    stack.push_back({root, tmin});

    while (!stack.empty()) {
        StackEntry entry = stack.back();
        stack.pop_back();

        const BVHNode &node = nodes[entry.nodeId];
        float nodeNear = tmin;
        if (statsEnabled()) {
            sBBoxTests.fetch_add(1, std::memory_order_relaxed);
        }
        if (!intersectAABB(node.min, node.max, r, tmin, h.getT(), nodeNear)) {
            continue;
        }

        if (node.leaf) {
            for (int i = 0; i < node.count; ++i) {
                int triId = primitiveOrder[node.start + i];
                result |= intersectTriangle(triId, r, h, tmin);
            }
            continue;
        }

        float leftNear = tmin;
        float rightNear = tmin;
        bool hitLeft = intersectAABB(nodes[node.left].min, nodes[node.left].max, r, tmin, h.getT(), leftNear);
        bool hitRight = intersectAABB(nodes[node.right].min, nodes[node.right].max, r, tmin, h.getT(), rightNear);

        if (statsEnabled()) {
            sBBoxTests.fetch_add((hitLeft ? 1 : 0) + (hitRight ? 1 : 0), std::memory_order_relaxed);
        }

        if (hitLeft && hitRight) {
            if (leftNear < rightNear) {
                stack.push_back({node.right, rightNear});
                stack.push_back({node.left, leftNear});
            } else {
                stack.push_back({node.left, leftNear});
                stack.push_back({node.right, rightNear});
            }
        } else if (hitLeft) {
            stack.push_back({node.left, leftNear});
        } else if (hitRight) {
            stack.push_back({node.right, rightNear});
        }
    }

    return result;
}

bool Mesh::intersectTriangle(int triId, const Ray &r, Hit &h, float tmin) const {
    if (statsEnabled()) {
        sTriangleTests.fetch_add(1, std::memory_order_relaxed);
    }

    const TriangleIndex &triIndex = t[triId];
    const Vector3f &a = v[triIndex[0]];
    const Vector3f &b = v[triIndex[1]];
    const Vector3f &c = v[triIndex[2]];
    Vector3f e1 = b - a;
    Vector3f e2 = c - a;
    Vector3f P = Vector3f::cross(r.getDirection(), e2);
    float det = Vector3f::dot(e1, P);
    Vector3f T = r.getOrigin() - a;
    Vector3f Q = Vector3f::cross(T, e1);
    if (fabs(det) < 1e-6f) {
        return false;
    }
    float u = Vector3f::dot(T, P) / det;
    float vBary = Vector3f::dot(r.getDirection(), Q) / det;
    float tHit = Vector3f::dot(e2, Q) / det;
    if (tHit > tmin && tHit < h.getT() && 0.0f <= u && u <= 1.0f && 0.0f <= vBary && vBary <= 1.0f && u + vBary <= 1.0f) {
        h.set(tHit, material, n[triId]);
        return true;
    }
    return false;
}

Mesh::Mesh(const char *filename, Material *material) : Object3D(material) {
    bvhEnabled = std::getenv("PA1_DISABLE_BVH") == nullptr;

    // Optional: Use tiny obj loader to replace this simple one.
    std::ifstream f;
    f.open(filename);
    if (!f.is_open()) {
        std::cout << "Cannot open " << filename << "\n";
        return;
    }
    std::string line;
    std::string vTok("v");
    std::string fTok("f");
    std::string texTok("vt");
    char bslash = '/', space = ' ';
    std::string tok;
    int texID;
    while (true) {
        std::getline(f, line);
        if (f.eof()) {
            break;
        }
        if (line.size() < 3) {
            continue;
        }
        if (line.at(0) == '#') {
            continue;
        }
        std::stringstream ss(line);
        ss >> tok;
        if (tok == vTok) {
            Vector3f vec;
            ss >> vec[0] >> vec[1] >> vec[2];
            v.push_back(vec);
        } else if (tok == fTok) {
            if (line.find(bslash) != std::string::npos) {
                std::replace(line.begin(), line.end(), bslash, space);
                std::stringstream facess(line);
                TriangleIndex trig;
                facess >> tok;
                for (int ii = 0; ii < 3; ii++) {
                    facess >> trig[ii] >> texID;
                    trig[ii]--;
                }
                t.push_back(trig);
            } else {
                TriangleIndex trig;
                for (int ii = 0; ii < 3; ii++) {
                    ss >> trig[ii];
                    trig[ii]--;
                }
                t.push_back(trig);
            }
        } else if (tok == texTok) {
            Vector2f texcoord;
            ss >> texcoord[0];
            ss >> texcoord[1];
        }
    }
    computeNormal();
    buildAcceleration();

    f.close();
}

void Mesh::computeNormal() {
    n.resize(t.size());
    for (int triId = 0; triId < (int) t.size(); ++triId) {
        TriangleIndex& triIndex = t[triId];
        Vector3f a = v[triIndex[1]] - v[triIndex[0]];
        Vector3f b = v[triIndex[2]] - v[triIndex[0]];
        b = Vector3f::cross(a, b);
        n[triId] = b / b.length();
    }
}

void Mesh::buildAcceleration() {
    primitiveBounds.resize(t.size());
    primitiveOrder.resize(t.size());
    for (int triId = 0; triId < (int)t.size(); ++triId) {
        const TriangleIndex &triIndex = t[triId];
        const Vector3f &a = v[triIndex[0]];
        const Vector3f &b = v[triIndex[1]];
        const Vector3f &c = v[triIndex[2]];
        Vector3f boundsMin = vecMin(a, vecMin(b, c));
        Vector3f boundsMax = vecMax(a, vecMax(b, c));
        primitiveBounds[triId] = {boundsMin, boundsMax, (boundsMin + boundsMax) * 0.5f};
        primitiveOrder[triId] = triId;
    }

    if (statsEnabled()) {
        sTrianglesLoaded.fetch_add((long long)t.size(), std::memory_order_relaxed);
    }

    if (!bvhEnabled || t.empty()) {
        return;
    }

    auto buildStart = std::chrono::steady_clock::now();
    nodes.clear();
    nodes.reserve(t.size() * 2);
    root = buildBVH(0, (int)primitiveOrder.size());
    auto buildEnd = std::chrono::steady_clock::now();

    if (statsEnabled()) {
        auto micros = std::chrono::duration_cast<std::chrono::microseconds>(buildEnd - buildStart).count();
        sBuildMicros.fetch_add(micros, std::memory_order_relaxed);
        sMeshesBuilt.fetch_add(1, std::memory_order_relaxed);
    }
}

int Mesh::buildBVH(int start, int end) {
    BVHNode node;
    node.start = start;
    node.count = end - start;
    node.leaf = false;

    Vector3f boundsMin(1e30f, 1e30f, 1e30f);
    Vector3f boundsMax(-1e30f, -1e30f, -1e30f);
    Vector3f centroidMin(1e30f, 1e30f, 1e30f);
    Vector3f centroidMax(-1e30f, -1e30f, -1e30f);
    for (int i = start; i < end; ++i) {
        const PrimitiveBounds &primitive = primitiveBounds[primitiveOrder[i]];
        boundsMin = vecMin(boundsMin, primitive.min);
        boundsMax = vecMax(boundsMax, primitive.max);
        centroidMin = vecMin(centroidMin, primitive.centroid);
        centroidMax = vecMax(centroidMax, primitive.centroid);
    }
    node.min = boundsMin;
    node.max = boundsMax;

    int nodeIndex = (int)nodes.size();
    nodes.push_back(node);

    if (end - start <= maxLeafSize) {
        nodes[nodeIndex].leaf = true;
        return nodeIndex;
    }

    Vector3f extent = centroidMax - centroidMin;
    int axis = 0;
    if (extent[1] > extent[axis]) axis = 1;
    if (extent[2] > extent[axis]) axis = 2;

    if (extent[axis] < 1e-6f) {
        nodes[nodeIndex].leaf = true;
        return nodeIndex;
    }

    int mid = start + (end - start) / 2;
    std::nth_element(primitiveOrder.begin() + start, primitiveOrder.begin() + mid, primitiveOrder.begin() + end,
                     [&](int lhs, int rhs) {
                         return primitiveBounds[lhs].centroid[axis] < primitiveBounds[rhs].centroid[axis];
                     });

    nodes[nodeIndex].left = buildBVH(start, mid);
    nodes[nodeIndex].right = buildBVH(mid, end);
    nodes[nodeIndex].count = 0;
    return nodeIndex;
}

bool Mesh::statsEnabled() {
    static bool enabled = std::getenv("PA1_BVH_STATS") != nullptr;
    return enabled;
}

void Mesh::resetStats() {
    sBBoxTests.store(0, std::memory_order_relaxed);
    sTriangleTests.store(0, std::memory_order_relaxed);
    sMeshQueries.store(0, std::memory_order_relaxed);
    sBuildMicros.store(0, std::memory_order_relaxed);
    sMeshesBuilt.store(0, std::memory_order_relaxed);
    sTrianglesLoaded.store(0, std::memory_order_relaxed);
}

void Mesh::printStats(std::ostream &os) {
    os << "[BVH Stats] meshes=" << sMeshesBuilt.load(std::memory_order_relaxed)
       << ", triangles=" << sTrianglesLoaded.load(std::memory_order_relaxed)
       << ", mesh_queries=" << sMeshQueries.load(std::memory_order_relaxed)
       << ", bbox_tests=" << sBBoxTests.load(std::memory_order_relaxed)
       << ", triangle_tests=" << sTriangleTests.load(std::memory_order_relaxed)
       << ", build_ms=" << (sBuildMicros.load(std::memory_order_relaxed) / 1000.0)
       << std::endl;
}
