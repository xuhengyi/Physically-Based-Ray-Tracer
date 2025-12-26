//原创，PA1基础上添加景深
#ifndef CAMERA_H
#define CAMERA_H

#include "ray.hpp"
#include <vecmath.h>
#include <float.h>
#include <cmath>

class Camera
{
public:
    Camera(const Vector3f &center, const Vector3f &direction, const Vector3f &up, int imgW, int imgH)
    {
        this->center = center;
        this->direction = direction.normalized();
        this->horizontal = Vector3f::cross(this->direction, up).normalized();
        this->up = Vector3f::cross(this->horizontal, this->direction);
        this->width = imgW;
        this->height = imgH;
    }

    // Generate rays for each screen-space coordinate
    virtual Ray generateRay(const Vector2f &point, float &wavelength) = 0;
    virtual ~Camera() = default;

    int getWidth() const { return width; }
    int getHeight() const { return height; }

protected:
    // Extrinsic parameters
    Vector3f center;
    Vector3f direction;
    Vector3f up;
    Vector3f horizontal;
    // Intrinsic parameters
    int width;
    int height;
};
//PA1实现时参考课堂内容
// TODO: Implement Perspective camera
// You can add new functions or variables whenever needed.
class PerspectiveCamera : public Camera
{

public:
    PerspectiveCamera(const Vector3f &center, const Vector3f &direction,
                      const Vector3f &up, int imgW, int imgH, float angle, float aperture, float focusDist) : Camera(center, direction, up, imgW, imgH), lensRadius(aperture / 2), focusDistance(focusDist)
    {
        // angle is in radian.
        cx = imgW / 2;
        cy = imgH / 2;
        fx = cx / tan(angle / 2); // 水平方向上一个像素的距离在真实世界中对应的长度
        fy = fx;
        // 计算相机坐标系的基向量
        w = direction.normalized();
        u = Vector3f::cross(up, w).normalized();
        v = Vector3f::cross(w, u);
    }

    Ray generateRay(const Vector2f &point, float &wavelength) override
    {
        Vector3f drc = Vector3f((point[0] - cx) / fx, (point[1] - cy) / fy, 1).normalized(); // 视线方向
        Vector3f horizontal = Vector3f::cross(direction, up).normalized();
        Vector3f vertical = Vector3f::cross(horizontal, direction).normalized();
        Matrix3f R(horizontal, vertical, direction);

        // 随机采样镜头内的一个点
        float theta = 2 * M_PI * ((float)rand() / RAND_MAX);
        float r = ((float)rand() / RAND_MAX) * lensRadius;
        Vector3f rd = r * sin(theta) * up + r * cos(theta) * horizontal;
        // 计算焦点位置
        Vector3f focusPoint = center + focusDistance * (R * drc).normalized();
        // 返回经过随机镜头点和焦点的光线
        return Ray(center + rd, (focusPoint - center - rd).normalized(), wavelength);
    }

protected:
    float fx, fy, cx, cy;
    float lensRadius;    // 镜头光圈半径，用于景深效果
    float focusDistance; // 焦距，焦平面距离
    Vector3f u, v, w;    // 相机坐标系的基向量
};

#endif // CAMERA_H
