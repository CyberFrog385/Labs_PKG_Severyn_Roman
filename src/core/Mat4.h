#ifndef LABA6_MAT4_H
#define LABA6_MAT4_H

#include "core/Vec3.h"

namespace lab {

struct Vec4 {
    double x;
    double y;
    double z;
    double w;

    Vec4() : x(0.0), y(0.0), z(0.0), w(1.0) {}
    Vec4(double ax, double ay, double az, double aw) : x(ax), y(ay), z(az), w(aw) {}
};

struct Mat4 {
    double m[4][4];

    Mat4();
    static Mat4 Identity();
    static Mat4 Translation(double dx, double dy, double dz);
    static Mat4 Scaling(double sx, double sy, double sz);
    static Mat4 RotationX(double angle);
    static Mat4 RotationY(double angle);
    static Mat4 RotationZ(double angle);
    static Mat4 RotationAxis(const Vec3& p1, const Vec3& p2, double angle);
    static Mat4 LookAt(const Vec3& eye, const Vec3& target, const Vec3& up);
    static Mat4 Perspective(double fovY, double aspect, double zNear, double zFar);
    double Determinant3() const;
};

Mat4 operator*(const Mat4& a, const Mat4& b);
Vec4 operator*(const Mat4& a, const Vec4& v);
Vec3 TransformPoint(const Mat4& a, const Vec3& p);

}

#endif
