
//PA1未修改
#ifndef TRIANGLE_H
#define TRIANGLE_H

#include "object3d.hpp"
#include "mesh.hpp"
#include <vecmath.h>
#include <cmath>
#include <iostream>
using namespace std;

// TODO: implement this class and add more fields as necessary,
class Triangle : public Object3D
{

public:
    Triangle() = delete;

    // a b c are three vertex positions of the triangle
    Triangle(const Vector3f &a, const Vector3f &b, const Vector3f &c, Material *m) : Object3D(m), a(a), b(b), c(c)
    {
        vertices[0] = a;
        vertices[1] = b;
        vertices[2] = c;
        Vector3f e1 = b - a;
        Vector3f e2 = c - a;
        normal = Vector3f::cross(e1, e2).normalized();
    }
    //PA1实现时参考课堂内容
    bool intersect(const Ray &r, Hit &h, float tmin) override
    {
        Vector3f e1 = b - a;
        Vector3f e2 = c - a;
        Vector3f P = Vector3f::cross(r.getDirection(), e2);
        float det = Vector3f::dot(e1, P);
        Vector3f T = r.getOrigin() - a;
        Vector3f Q = Vector3f::cross(T, e1);
        if (fabs(det) < 1e-6) // 平行
            return false;
        float u = Vector3f::dot(T, P) / det;
        float v = Vector3f::dot(r.getDirection(), Q) / det;
        float t = Vector3f::dot(e2, Q) / det;
        if (t > tmin && t < h.getT() && 0.0f <= u && u <= 1.0f && 0.0 <= v && v <= 1.0f && u + v <= 1.0f) // 确保交点在三角形内
        {
            h.set(t, material, normal);
            return true;
        }
        return false;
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
        return Vector3f::ZERO;
    }
    Vector3f normal;
    Vector3f vertices[3];
    Vector3f a, b, c;

protected:
    
};

#endif // TRIANGLE_H
