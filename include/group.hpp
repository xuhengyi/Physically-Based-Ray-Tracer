//PA1简单修改适应代码逻辑
#ifndef GROUP_H
#define GROUP_H


#include "object3d.hpp"
#include "ray.hpp"
#include "hit.hpp"
#include <iostream>
#include <vector>


// TODO: Implement Group - add data structure to store a list of Object*
class Group : public Object3D {

public:

    Group() {

    }

    explicit Group (int num_objects) {
        objects.reserve(num_objects);
    }

    ~Group() override {

    }

    bool intersect(const Ray &r, Hit &h, float tmin) override {
        bool hit = false;
        for (auto &obj : objects) {//遍历所有物体并求交
            if (obj->intersect(r, h, tmin))
                hit = true;
        }
        return hit;
    }

    void addObject(int index, Object3D *obj) {
        objects.insert(objects.begin() + index, obj);
    }

    int getGroupSize() {
        return objects.size();
    }
    Object3D* getObject(int index) {
        return objects[index];
    }
    Vector3f getCenter() override
    {
        return Vector3f::ZERO;
    }
        Vector3f getNormal() override
    {
        return Vector3f::ZERO;
    }

    float getRadius() override
    {
        return 0.0f;
    }

private:
    std::vector<Object3D*> objects;
};

#endif
	
