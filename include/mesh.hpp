#ifndef MESH_H
#define MESH_H

#include <atomic>
#include <ostream>
#include <vector>
#include "object3d.hpp"
#include "triangle.hpp"
#include "Vector2f.h"
#include "Vector3f.h"


class Mesh : public Object3D {

public:
    Mesh(const char *filename, Material *m);

    struct PrimitiveBounds {
        Vector3f min;
        Vector3f max;
        Vector3f centroid;
    };

    struct BVHNode {
        Vector3f min;
        Vector3f max;
        int left = -1;
        int right = -1;
        int start = 0;
        int count = 0;
        bool leaf = false;
    };

    struct TriangleIndex {
        TriangleIndex() {
            x[0] = 0; x[1] = 0; x[2] = 0;
        }
        int &operator[](const int i) { return x[i]; }
        const int &operator[](const int i) const { return x[i]; }
        // By Computer Graphics convention, counterclockwise winding is front face
        int x[3]{};
    };

    std::vector<Vector3f> v;
    std::vector<TriangleIndex> t;
    std::vector<Vector3f> n;
    bool intersect(const Ray &r, Hit &h, float tmin) override;
    static void resetStats();
    static void printStats(std::ostream &os);
    static bool statsEnabled();

     Vector3f getCenter() override
    {
        return Vector3f::ZERO;
    }

    float getRadius() override
    {
        return 0.0f;
    }

    Vector3f getNormal() override
    {
        return Vector3f::ZERO;
    }

private:

    // Normal can be used for light estimation
    void computeNormal();
    void buildAcceleration();
    int buildBVH(int start, int end);
    bool intersectBruteForce(const Ray &r, Hit &h, float tmin) const;
    bool intersectBVH(const Ray &r, Hit &h, float tmin) const;
    bool intersectTriangle(int triId, const Ray &r, Hit &h, float tmin) const;

    std::vector<PrimitiveBounds> primitiveBounds;
    std::vector<int> primitiveOrder;
    std::vector<BVHNode> nodes;
    bool bvhEnabled = true;
    int root = -1;
    int maxLeafSize = 8;

    static std::atomic<long long> sBBoxTests;
    static std::atomic<long long> sTriangleTests;
    static std::atomic<long long> sMeshQueries;
    static std::atomic<long long> sBuildMicros;
    static std::atomic<long long> sMeshesBuilt;
    static std::atomic<long long> sTrianglesLoaded;
};

#endif
