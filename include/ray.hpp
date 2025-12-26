//PA1基础上简单修改，添加波长属性以实现色散，虽然最后放弃实现
#ifndef RAY_H
#define RAY_H

#include <cassert>
#include <iostream>
#include <Vector3f.h>

// Ray class mostly copied from Peter Shirley and Keith Morley
class Ray {
public:

    Ray() = delete;
    Ray(const Vector3f &orig, const Vector3f &dir,const float& wave) {
        origin = orig;
        direction = dir;
        wavelength = wave;
    }

    Ray(const Ray &r) {
        origin = r.origin;
        direction = r.direction;
        wavelength = r.wavelength;
    }

    const Vector3f &getOrigin() const {
        return origin;
    }

    const Vector3f &getDirection() const {
        return direction;
    }

    Vector3f pointAtParameter(float t) const {
        return origin + direction * t;
    }
    const float &getWaveLength() const {
        return wavelength;
    }


private:

    Vector3f origin;
    Vector3f direction;
    float wavelength;
};

inline std::ostream &operator<<(std::ostream &os, const Ray &r) {
    os << "Ray <" << r.getOrigin() << ", " << r.getDirection() << ">";
    return os;
}

#endif // RAY_H
