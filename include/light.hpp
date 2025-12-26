//原创，圆盘面光源
#ifndef LIGHT_H
#define LIGHT_H

#include <Vector3f.h>
#include "object3d.hpp"
#include <vecmath.h>
#include <cmath>

class Light : public Object3D
{
public:
    Light() : normal(Vector3f(0, 1, 0)), center(Vector3f(0, 0, 0)), radius(0),d(0)
    {
    }

    Light(const Vector3f &normal, float d, Material *material,Vector3f c,float r) : Object3D(material), normal(normal.normalized()), d(d),center(c),radius(r)
    {
    }

    virtual ~Light() override = default;
    bool intersect(const Ray &r, Hit &h, float tmin) override
    {
        float denominator = Vector3f::dot(normal, r.getDirection());
        if (fabs(denominator) < 1e-6)
        {
            return false;
        }
        float t = (d - Vector3f::dot(normal, r.getOrigin())) / denominator;
        if (t > tmin && t < h.getT())
        {
            Vector3f intersectionPoint=r.getOrigin() + r.getDirection() * t;
            Vector3f toCenter = intersectionPoint - center;
            if (toCenter.length() <= radius) {
                h.set(t, material, normal);
                return true;
            }
        }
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
        return normal;
    }
    

protected:
    Vector3f normal;
    float radius;
    Vector3f center;
    float d;
};

#endif // LIGHT_H
