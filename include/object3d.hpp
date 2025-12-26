//PA1基础上简单修改适应代码逻辑
#ifndef OBJECT3D_H
#define OBJECT3D_H

#include "ray.hpp"
#include "hit.hpp"
#include "material.hpp"

// Base class for all 3d entities.
class Object3D {
public:
    Object3D() : material(nullptr) {}

    virtual ~Object3D() = default;

    explicit Object3D(Material *material) {
        this->material = material;
    }

    // Intersect Ray with this object. If hit, store information in hit structure.
    virtual bool intersect(const Ray &r, Hit &h, float tmin) = 0;
    //1
    Material *getMaterial() const { return material; }
    virtual Vector3f getCenter()=0;
    virtual float getRadius()=0;
    virtual Vector3f getNormal()=0;

protected:

    Material *material;
};

#endif

