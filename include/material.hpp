//PA1基础上原创
#ifndef MATERIAL_H
#define MATERIAL_H

#include <cassert>
#include <vecmath.h>

#include "ray.hpp"
#include "hit.hpp"
#include <iostream>

class Material
{
public:
    explicit Material(const Vector3f &color, const Vector3f &light = Vector3f::ZERO, float reflection = 0.0, float refraction = 0.0, float refractionIndex = 1.0) : color(color), light(light), reflection(reflection), refraction(refraction), refractionIndex(refractionIndex)
    {
    }

    virtual ~Material() = default;

    Vector3f getColor() const { return color; }
    Vector3f getLight() const { return light; }
    float getReflection() const { return reflection; }
    float getRefraction() const { return refraction; }
    float getRefractionIndex()
    {
        return refractionIndex;
    }

protected:
    Vector3f color;        // 漫反射颜色
    Vector3f light;        // 光源颜色
    float reflection;      // 理想反射
    float refraction;      // 理想折射
    float refractionIndex; // 折射率

    float clamp(float x)
    {
        return x < 0 ? 0 : x;
    }
};

#endif // MATERIAL_H
