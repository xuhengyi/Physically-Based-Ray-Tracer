#ifndef SPHERE_H
#define SPHERE_H

#include "object3d.hpp"
#include <vecmath.h>
#include <cmath>

// TODO: Implement functions and add more fields as necessary

class Sphere : public Object3D
{
public:
    Sphere() : radius(0), center(0, 0, 0)
    {
        // unit ball at the center
    }

    Sphere(const Vector3f &center, float radius, Material *material) : Object3D(material), center(center), radius(radius)
    {
        //
    }

    ~Sphere() override = default;
    //PA1实现时参考课堂内容
    bool intersect(const Ray &r, Hit &h, float tmin) override
    {
        Vector3f l = center - r.getOrigin(); // 光源指向球心的向量
        Vector3f Rd = r.getDirection().normalized();
        float tp = Vector3f::dot(l, Rd);              // 垂足
        float d2 = fabs(l.squaredLength() - tp * tp); // 点到球心的距离的平方
        if (sqrt(d2) > radius)
            return false;
        float t = tp - sqrt(fabs(radius * radius - d2)); // 交点
        if (t > tmin && t < h.getT())
        {
            Vector3f P(r.getOrigin() + Rd * t);
            Vector3f norm((P - center).normalized()); // 法向
            h.set(t, material, norm);
            return true;
        }
        else
            return false;
    }
    
    Vector3f getCenter() override
    {
        return center;
    }

    float getRadius() override
    {
        return radius;
    }
    Vector3f getNormal() override
    {
        return Vector3f::ZERO;
    }

protected:
    Vector3f center;
    float radius;
};
//运动模糊逻辑参考https://github.com/zrporz/THU-CG-2023/tree/main
class MovingSphere : public Sphere {
public:
    Vector3f velocity;

    MovingSphere(const Vector3f& center, float radius, Material* material, const Vector3f& velocity)
        : Sphere(center, radius, material), velocity(velocity) {
            srand(static_cast<unsigned>(time(0)));
        }

    bool intersect(const Ray &r, Hit &h, float tmin) override {
        float ra = static_cast<float>(rand()) / RAND_MAX;
        Vector3f origin = (r.getOrigin() - ra*velocity); //运动模糊
        Vector3f l = center - origin; // 光源指向球心的向量
        Vector3f Rd = r.getDirection().normalized();
        float tp = Vector3f::dot(l, Rd);              // 垂足
        float d2 = fabs(l.squaredLength() - tp * tp); // 点到球心的距离的平方
        if (sqrt(d2) > radius)
            return false;
        float t = tp - sqrt(fabs(radius * radius - d2)); // 交点
        if (t > tmin && t < h.getT())
        {
            Vector3f P(r.getOrigin() + Rd * t);
            Vector3f norm((P - center).normalized()); // 法向
            h.set(t, material, norm);
            return true;
        }
        else
            return false;
    }
};

#endif
