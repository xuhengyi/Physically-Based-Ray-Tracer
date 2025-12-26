//纹理贴图部分逻辑参考https://github.com/fan-wenxiang/Homework_Graphics/tree/master
//凹凸贴图及法线贴图原创
#ifndef PLANE_H
#define PLANE_H

#include "object3d.hpp"
#include <vecmath.h>
#include <cmath>
#include "image.hpp"

class Plane : public Object3D
{
public:
    Plane() : normal(Vector3f(0, 1, 0)), d(0), texture(false), bumpMap(false), image(nullptr) {}

    Plane(const Vector3f &normal, float d, Material *material, bool useTexture, bool useBumpMap, bool useNormalMap, const char *file,
          const Vector3f &p1, const Vector3f &p2, const Vector3f &p3, const Vector3f &p4)
        : Object3D(material), normal(normal.normalized()), d(d), texture(useTexture), bumpMap(useBumpMap), normalMap(useNormalMap), image(nullptr)
    {
        if (useTexture || useBumpMap || useNormalMap)
        {
            image = Image::LoadTGA(file);
            if (!image)
            {
                std::cerr << "Error loading texture or bump map: " << file << std::endl;
                texture = false;
                bumpMap = false;
            }
            else
            {
                original = p3;
                y = (p1 - p3).normalized();
                x = (p4 - p3).normalized();
                maxX = Vector3f::dot(x, (p2 - p3));
                maxY = Vector3f::dot(y, (p2 - p3));
            }
        }
    }

    ~Plane() override
    {
        delete image;
    }

    bool intersect(const Ray &r, Hit &h, float tmin) override
    {
        float denominator = Vector3f::dot(normal, r.getDirection());
        if (fabs(denominator) < 1e-6)
        {
            return false;
        }

        float t = (d - Vector3f::dot(normal, r.getOrigin())) / denominator;
        if (t < tmin || t >= h.getT())
            return false;

        Vector3f point = r.pointAtParameter(t);
        Vector3f color = Vector3f::ZERO;
        bool useTexture = false;

        // 默认法线
        Vector3f bumpedNormal = normal;

        if (texture || bumpMap || normalMap)
        {
            float dx = Vector3f::dot(point - original, x);
            float dy = Vector3f::dot(point - original, y);

            // 确保 (dx, dy) 在有效范围内
            if (dx < 0 || dx > maxX || dy < 0 || dy > maxY)
            {
                color = Vector3f::ZERO;
            }
            else
            {
                // 计算纹理坐标 (u, v) 在图片上的像素位置
                float u = dx / maxX;
                float v = dy / maxY;
                int ix = static_cast<int>(u * (image->Width() - 1));
                int iy = static_cast<int>(v * (image->Height() - 1));

                if (texture)
                {
                    color = image->GetPixel(ix, iy);
                    useTexture = true;
                }

                if (normalMap)
                {
                    // 读取法线贴图
                    Vector3f norm = image->GetPixel(ix, iy);
                    norm = norm * 2.0 - 1.0; // 将 [0,1] 范围的 RGB 变换为 [-1,1] 范围的法线
                    norm.normalize();        // 归一化

                    // 计算法线贴图的坐标系
                    Vector3f tangent = x;
                    Vector3f bitangent = y;
                    Matrix3f TBN(tangent, bitangent, normal); // 切线-副切线-法线坐标系

                    // 将法线贴图中的法线信息转换到世界坐标系中
                    bumpedNormal = TBN * norm;
                }
                if (bumpMap)
                {
                    // 获取凹凸贴图的灰度值
                    float gray = (image->GetPixel(ix, iy)[0] / 255.0f - 0.5f) * 8.0f;
                    float du = 1.0f / (image->Width() - 1);
                    float dv = 1.0f / (image->Height() - 1);
                    // 计算梯度
                    float gradX = ((image->GetPixel((ix + 1) % image->Width(), iy)[0] / 255.0f - 0.5f) * 2.0f - (image->GetPixel((ix - 1 + image->Width()) % image->Width(), iy)[0] / 255.0f - 0.5f) * 2.0f) * 0.5f / du;
                    float gradY = ((image->GetPixel(ix, (iy + 1) % image->Height())[0] / 255.0f - 0.5f) * 2.0f - (image->GetPixel(ix, (iy - 1 + image->Height()) % image->Height())[0] / 255.0f - 0.5f) * 2.0f) * 0.5f / dv;

                    // 计算扰动法线
                    Vector2f grad(gradX, gradY);
                    if (fabs(gray) > 1e-4)
                    {
                        Vector3f tangent = x;
                        Vector3f bitangent = y;
                        Vector3f pu = tangent * grad[0];
                        Vector3f pv = bitangent * grad[1];
                        Vector3f perturbation = normal + pu + pv;
                        bumpedNormal = perturbation.normalized();
                    }
                }
            }
        }

        if (Vector3f::dot(bumpedNormal, r.getDirection()) > 0)
            h.set(t, material, -bumpedNormal, useTexture, color);
        else
            h.set(t, material, bumpedNormal, useTexture, color);

        return true;
    }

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
        return normal;
    }

protected:
    Vector3f normal;
    float d;
    bool texture;
    bool bumpMap;
    bool normalMap;
    Vector3f original;
    Vector3f x;
    Vector3f y;
    float maxX;
    float maxY;
    Image *image;
};

#endif // PLANE_H
