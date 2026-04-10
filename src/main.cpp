/**
 * Physically Based Ray Tracer
 *
 * Offline renderer supporting:
 * - Monte Carlo path tracing
 * - Next Event Estimation (NEE) for direct lighting
 * - Multiple BRDF models (diffuse, specular, glossy, dielectric)
 * - Texture mapping and normal mapping
 * - Anti-aliasing and multi-threading
 */

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <ctime>
#include <chrono>
#include <vector>

#include "camera.hpp"
#include "group.hpp"
#include "image.hpp"
#include "light.hpp"
#include "mesh.hpp"
#include "scene_parser.hpp"
#include "material.hpp"

using namespace std;

// Global flag for enabling Next Event Estimation optimization
bool useNEE;
/**
 * Sample a point on area light surface for Next Event Estimation
 *
 * @param light The light object to sample from
 * @param lightMaterial Material properties of the light
 * @param hitPos Position of the surface point being shaded
 * @param Xi Random number generator state
 * @return Randomly sampled point on light surface
 */
Vector3f sampleFromLight(Object3D *light, Material *lightMaterial, Vector3f hitPos, unsigned short *Xi)
{
    Vector3f lightPos = light->getCenter();
    float lightRadius = light->getRadius();
    Vector3f lightRadiance = lightMaterial->getLight();   // 光源的发光颜色
    Vector3f lightNorm = light->getNormal().normalized(); // 光源法线
                                                          // 均匀采样光源表面上的一个点
    float u1 = erand48(Xi);
    float u2 = erand48(Xi);
    float r = lightRadius * sqrt(u1);
    float theta = 2.0f * M_PI * u2;
    float x = r * cos(theta);
    float y = r * sin(theta);
    // 计算圆盘的切向量和副切向量
    Vector3f tangent = Vector3f::cross(lightNorm, Vector3f(1, 0, 0));
    if (tangent.length() < 1e-6)
    {
        tangent = Vector3f::cross(lightNorm, Vector3f(0, 1, 0));
    }
    tangent = tangent.normalized();
    Vector3f bitangent = Vector3f::cross(lightNorm, tangent).normalized();
    // 将采样点转换到世界坐标系
    Vector3f samplePos = lightPos + x * tangent + y * bitangent;

    return samplePos;
}
/**
 * Next Event Estimation - Direct lighting contribution calculation
 * Estimates direct illumination from light sources to reduce variance in path tracing
 *
 * @param nl Surface normal (oriented towards incoming ray)
 * @param hitPos Intersection point position
 * @param f Surface color/albedo
 * @param group Scene geometry and lights
 * @param Xi Random number generator state
 * @param ray Incoming ray
 * @return Direct lighting contribution from all lights
 */
Vector3f NEE(Vector3f nl, Vector3f hitPos, Vector3f f, Group *group, unsigned short *Xi, const Ray ray)
{
    Vector3f Ldir = Vector3f::ZERO; // 初始化最终颜色为黑色
    for (int i = 0; i < group->getGroupSize(); ++i)
    {
        Material *lightMaterial = group->getObject(i)->getMaterial();
        if (lightMaterial && lightMaterial->getLight() != Vector3f::ZERO)
        {
            // 光源
            Vector3f lightPos = group->getObject(i)->getCenter();
            float lightRadius = group->getObject(i)->getRadius();
            Vector3f lightRadiance = lightMaterial->getLight();                 // 光源的发光颜色
            Vector3f lightNorm = group->getObject(i)->getNormal().normalized(); // 光源法线

            float pdf = 1.0 / (M_PI * lightRadius * lightRadius);                                 // 圆上的均匀采样PDF
            Vector3f samplePos = sampleFromLight(group->getObject(i), lightMaterial, hitPos, Xi); // 光源采样点
            Vector3f lightDir = (hitPos - samplePos).normalized();                                // 光源指向物体
            float distance = (samplePos - hitPos).length() * (samplePos - hitPos).length();       // 二者距离
            float cosTheta = Vector3f::dot(lightDir, nl);                                         // 物体夹角
            float cosTheta2 = Vector3f::dot(lightDir, lightNorm);                                 // 光源夹角
            Ray shadowRay(hitPos, -lightDir, ray.getWaveLength());
            Hit shadowHit;
            bool isVisible = group->intersect(shadowRay, shadowHit, 0.001) && shadowHit.getMaterial() == lightMaterial; // 首个命中应当是当前光源
            if (!isVisible || cosTheta >= 0.0f || cosTheta2 >= 0.0f)
            {
                continue;
            }
            if (distance > 0.0f)
            {
                Ldir += (f / M_PI * lightRadiance * cosTheta * cosTheta2) / distance / pdf;
            }
        }
    }
    return Ldir;
}
Vector3f randRay(Vector3f nl, unsigned short *Xi, bool cosweit)
{
    Vector3f w = nl; // 反射面法向量
    Vector3f u;
    if (fabs(w[0]) > 0.1)
        u = Vector3f::cross(Vector3f(0, 1, 0), w).normalized();
    else
        u = Vector3f::cross(Vector3f(1, 0, 0), w).normalized();
    Vector3f v = Vector3f::cross(w, u);
    Vector3f d = Vector3f::ZERO;
    if (cosweit)
    {
        // Cosine-weighted采样
        double r1 = 2 * M_PI * erand48(Xi);
        double r2 = erand48(Xi);
        double r2s = sqrt(r2);
        d = (u * cos(r1) * r2s + v * sin(r1) * r2s + w * sqrt(1 - r2)).normalized();
    }
    else
    {
        // 均匀球面采样
        double z = erand48(Xi);
        double theta = 2.0 * M_PI * erand48(Xi);
        double r = sqrt(1.0 - z * z); // 圆的半径
        Vector3f localDirection(r * cos(theta), r * sin(theta), z);
        d = (u * localDirection[0] + v * localDirection[1] + w * localDirection[2]).normalized();
    }

    return d;
}
/**
 * Main path tracing function implementing Monte Carlo light transport
 * Supports multiple material types: diffuse, specular, glossy, and dielectric
 *
 * @param ray Incoming ray to trace
 * @param group Scene containing geometry and lights
 * @param depth Current recursion depth
 * @param Xi Random number generator state
 * @return Radiance contribution along this ray path
 */
Vector3f pathTrace(const Ray &ray, Group *group, int depth, unsigned short *Xi)
{
    Hit hit;
    bool isIntersect = group->intersect(ray, hit, 0.001); // 检测光线是否与场景中的物体相交
    if (!isIntersect)
    { // 如果光线没有与任何物体相交，返回背景颜色
        return Vector3f::ZERO;
    }

    Material *material = hit.getMaterial();                                               // 获取交点处的材质
    Vector3f hitPos = ray.getOrigin() + ray.getDirection() * hit.getT();                  // 交点的位置
    Vector3f normal = hit.getNormal().normalized();                                       // 获取交点处的法线
    Vector3f nl = Vector3f::dot(normal, ray.getDirection()) < 0 ? normal : (-1) * normal; // 确保法线朝向入射光线
    Vector3f f = hit.isTexture() ? hit.getTextureColor() : hit.getMaterial()->getColor(); // 物体的颜色
    double p = f[0] > f[1] && f[0] > f[2] ? f[0] : f[1] > f[2] ? f[1]
                                                               : f[2]; // 反射概率的最大分量

    if (++depth > 5)
    { // Russian Roulette 终止
        if (erand48(Xi) < p)
            f = f * (1 / p);
        else
            return material->getLight(); // 物体的发光
    }

    Vector3f Lindir = Vector3f::ZERO;
    if (material->getReflection() >= 0.0 && material->getRefraction() == 0.0)
    { // 反射处理

        Vector3f d = randRay(nl, Xi, 1);
        if (material->getReflection() == 0.0)
        { // 漫反射
            if (useNEE)
            {
                Vector3f Ldir = NEE(nl, hitPos, material->getColor(), group, Xi, ray);
                Vector3f Lindir = Vector3f::ZERO;
                Hit lighthit;
                bool isLightIntersect = group->intersect(Ray(hitPos, d, ray.getWaveLength()), lighthit, 0.001);
                if (isLightIntersect && lighthit.getMaterial()->getLight() == Vector3f::ZERO)//如果没有打到光源
                {
                    Lindir = material->getLight() + f * pathTrace(Ray(hitPos, d, ray.getWaveLength()), group, depth, Xi);
                }
                return  (Lindir + Ldir);
            }
            else
                return material->getLight() + f * pathTrace(Ray(hitPos, d, ray.getWaveLength()), group, depth, Xi);
        }
        else if (material->getReflection() == 1.0)
        { // 镜面反射
            Vector3f reflectDir = ray.getDirection() - normal * 2 * Vector3f::dot(normal, ray.getDirection());
            return material->getLight() + f * pathTrace(Ray(hitPos, reflectDir, ray.getWaveLength()), group, depth, Xi);
        }
        else
        { // glossy材质
            Vector3f rr = Vector3f::ZERO;
            float theta = 0.5 * acos(material->getReflection()); // 自定义采样角度，越粗糙角越大
            while (true)                                         // 舍弃不满足采样角的采样
            {
                rr = randRay(nl, Xi, 0);
                float angle = acos(Vector3f::dot(nl, rr));
                if (angle < theta)
                    break;
            }
            return material->getLight() + f * pathTrace(Ray(hitPos, rr, ray.getWaveLength()), group, depth, Xi) * Vector3f::dot(-ray.getDirection(), nl) / M_PI;
        }
    }
    else
    {
        // 折射处理
        Ray reflRay(hitPos, ray.getDirection() - normal * 2 * Vector3f::dot(normal, ray.getDirection()), ray.getWaveLength()); // 镜面反射方向
        bool into = Vector3f::dot(normal, nl) > 0;                                                                             // 是否由空气进入物体
        double nc = 1;
        double nt = material->getRefractionIndex(); // 物体折射率
        double nnt = into ? nc / nt : nt / nc;      // 折射率比值
        double ddn = Vector3f::dot(ray.getDirection(), nl), cos2t;
        if ((cos2t = 1 - nnt * nnt * (1 - ddn * ddn)) < 0)
        { // 全反射
            return material->getLight() + f * pathTrace(reflRay, group, depth, Xi);
        }
        Vector3f tdir = (ray.getDirection() * nnt - normal * ((into ? 1 : -1) * (ddn * nnt + sqrt(cos2t)))).normalized();
        double a = nt - nc, b = nt + nc, R0 = a * a / (b * b), c = 1 - (into ? -ddn : Vector3f::dot(tdir, normal));
        double Re = R0 + (1 - R0) * c * c * c * c * c, Tr = 1 - Re, P = 0.25 + 0.5 * Re, RP = Re / P, TP = Tr / (1 - P);
        return material->getLight() + f * (depth > 2 ? (erand48(Xi) < P ? // Russian roulette
                                                            pathTrace(reflRay, group, depth, Xi) * RP
                                                                        : pathTrace(Ray(hitPos, tdir, ray.getWaveLength()), group, depth, Xi) * TP)
                                                     : pathTrace(reflRay, group, depth, Xi) * Re + pathTrace(Ray(hitPos, tdir, ray.getWaveLength()), group, depth, Xi) * Tr);
    }
}

inline double clamp(double x) { return x < 0 ? 0 : x > 1 ? 1
                                                         : x; }

int main(int argc, char *argv[])
{
    if (argc != 5)
    {
        cout << "Usage: ./PA1 <input scene file> <output bmp file> <samples> <use_nee: 0|1>" << endl;
        return 1;
    }

    string inputFile = argv[1];
    string outputFile = argv[2];
    int samples = atoi(argv[3]); // 每个像素的采样数
    useNEE = string(argv[4]) == "1";

    if (Mesh::statsEnabled())
    {
        Mesh::resetStats();
    }

    SceneParser sceneParser(inputFile.c_str());
    Camera *camera = sceneParser.getCamera();
    Group *group = sceneParser.getGroup();
    Image outImg(camera->getWidth(), camera->getHeight());
    auto renderStart = std::chrono::steady_clock::now();

    std::vector<float> wavelengths = {450, 550, 650}; // 蓝、绿、红三种波长

// 遍历图像中的每个像素
#pragma omp parallel for schedule(dynamic, 1)
    for (int y = 0; y < camera->getHeight(); ++y)
    {
        unsigned short Xi[3] = {0, 0, (unsigned short)(y * y * y)};
        for (int x = 0; x < camera->getWidth(); ++x)
        {
            Vector3f color = Vector3f::ZERO; // 初始化颜色为黑色
            for (int sx = 0; sx < 2; sx++)
            { // 对每个像素分成四个小像素，实现抗锯齿功能
                for (int sy = 0; sy < 2; sy++)
                {
                    for (int i = 0; i < samples; i++)
                    {
                        double r1 = erand48(Xi);
                        double dx = r1 < 1 ? sqrt(r1) - 1 : 1 - sqrt(2 - r1);
                        double r2 = erand48(Xi);
                        double dy = r2 < 1 ? sqrt(r2) - 1 : 1 - sqrt(2 - r2);

                        int randomNumber = erand48(Xi) * 3;
                        float wavelength = wavelengths[randomNumber]; // 为每条光线分配一个波长，为色散准备，最后没用到
                        Ray ray = camera->generateRay(Vector2f((sx + dx + 0.5) / 2 + x, (sy + dy + 0.5) / 2 + y), wavelength, Xi);

                        color += pathTrace(ray, group, 0, Xi) / (samples * 4); // 累加颜色并平均
                    }
                }
            }

            // 将最终颜色设置到输出图像的像素上
            outImg.SetPixel(x, y, color);
        }
    }

    cout << "Rendering complete. Saving image to " << outputFile << endl;
    outImg.SaveBMP(outputFile.c_str());
    auto renderEnd = std::chrono::steady_clock::now();
    double renderSeconds = std::chrono::duration_cast<std::chrono::milliseconds>(renderEnd - renderStart).count() / 1000.0;
    cout << "Render time: " << renderSeconds << " s" << endl;
    cout << "Mesh acceleration: " << (std::getenv("PA1_DISABLE_BVH") == nullptr ? "BVH" : "brute_force") << endl;
    if (Mesh::statsEnabled())
    {
        Mesh::printStats(cout);
    }

    return 0;
}
