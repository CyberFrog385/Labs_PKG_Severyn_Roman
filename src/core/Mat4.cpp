#include "core/Mat4.h"

#include <cmath>

namespace lab {

Mat4::Mat4() {
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            m[i][j] = 0.0;
        }
    }
}

Mat4 Mat4::Identity() {
    Mat4 r;
    for (int i = 0; i < 4; ++i) {
        r.m[i][i] = 1.0;
    }
    return r;
}

Mat4 Mat4::Translation(double dx, double dy, double dz) {
    Mat4 r = Identity();
    r.m[0][3] = dx;
    r.m[1][3] = dy;
    r.m[2][3] = dz;
    return r;
}

Mat4 Mat4::Scaling(double sx, double sy, double sz) {
    Mat4 r = Identity();
    r.m[0][0] = sx;
    r.m[1][1] = sy;
    r.m[2][2] = sz;
    return r;
}

Mat4 Mat4::RotationX(double angle) {
    Mat4 r = Identity();
    const double c = std::cos(angle);
    const double s = std::sin(angle);
    r.m[1][1] = c;
    r.m[1][2] = -s;
    r.m[2][1] = s;
    r.m[2][2] = c;
    return r;
}

Mat4 Mat4::RotationY(double angle) {
    Mat4 r = Identity();
    const double c = std::cos(angle);
    const double s = std::sin(angle);
    r.m[0][0] = c;
    r.m[0][2] = s;
    r.m[2][0] = -s;
    r.m[2][2] = c;
    return r;
}

Mat4 Mat4::RotationZ(double angle) {
    Mat4 r = Identity();
    const double c = std::cos(angle);
    const double s = std::sin(angle);
    r.m[0][0] = c;
    r.m[0][1] = -s;
    r.m[1][0] = s;
    r.m[1][1] = c;
    return r;
}

Mat4 Mat4::RotationAxis(const Vec3& p1, const Vec3& p2, double angle) {
    const Vec3 u = Normalize(p2 - p1);
    const double c = std::cos(angle);
    const double s = std::sin(angle);
    const double t = 1.0 - c;

    Mat4 rodrigues = Identity();
    rodrigues.m[0][0] = t * u.x * u.x + c;
    rodrigues.m[0][1] = t * u.x * u.y - s * u.z;
    rodrigues.m[0][2] = t * u.x * u.z + s * u.y;
    rodrigues.m[1][0] = t * u.x * u.y + s * u.z;
    rodrigues.m[1][1] = t * u.y * u.y + c;
    rodrigues.m[1][2] = t * u.y * u.z - s * u.x;
    rodrigues.m[2][0] = t * u.x * u.z - s * u.y;
    rodrigues.m[2][1] = t * u.y * u.z + s * u.x;
    rodrigues.m[2][2] = t * u.z * u.z + c;

    return Translation(p1.x, p1.y, p1.z) * rodrigues *
           Translation(-p1.x, -p1.y, -p1.z);
}

Mat4 Mat4::LookAt(const Vec3& eye, const Vec3& target, const Vec3& up) {
    const Vec3 forward = Normalize(target - eye);
    const Vec3 right = Normalize(Cross(forward, up));
    const Vec3 camUp = Cross(right, forward);

    Mat4 r = Identity();
    r.m[0][0] = right.x;
    r.m[0][1] = right.y;
    r.m[0][2] = right.z;
    r.m[1][0] = camUp.x;
    r.m[1][1] = camUp.y;
    r.m[1][2] = camUp.z;
    r.m[2][0] = -forward.x;
    r.m[2][1] = -forward.y;
    r.m[2][2] = -forward.z;
    r.m[0][3] = -Dot(right, eye);
    r.m[1][3] = -Dot(camUp, eye);
    r.m[2][3] = Dot(forward, eye);
    return r;
}

Mat4 Mat4::Perspective(double fovY, double aspect, double zNear, double zFar) {
    const double f = 1.0 / std::tan(fovY * 0.5);
    Mat4 r;
    r.m[0][0] = f / aspect;
    r.m[1][1] = f;
    r.m[2][2] = (zFar + zNear) / (zNear - zFar);
    r.m[2][3] = 2.0 * zFar * zNear / (zNear - zFar);
    r.m[3][2] = -1.0;
    return r;
}

double Mat4::Determinant3() const {
    return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) -
           m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
           m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
}

Mat4 operator*(const Mat4& a, const Mat4& b) {
    Mat4 r;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 4; ++k) {
                sum += a.m[i][k] * b.m[k][j];
            }
            r.m[i][j] = sum;
        }
    }
    return r;
}

Vec4 operator*(const Mat4& a, const Vec4& v) {
    const double in[4] = {v.x, v.y, v.z, v.w};
    double out[4];
    for (int i = 0; i < 4; ++i) {
        out[i] = a.m[i][0] * in[0] + a.m[i][1] * in[1] +
                 a.m[i][2] * in[2] + a.m[i][3] * in[3];
    }
    return Vec4(out[0], out[1], out[2], out[3]);
}

Vec3 TransformPoint(const Mat4& a, const Vec3& p) {
    const Vec4 r = a * Vec4(p.x, p.y, p.z, 1.0);
    if (std::fabs(r.w) < 1e-12) {
        return Vec3(r.x, r.y, r.z);
    }
    return Vec3(r.x / r.w, r.y / r.w, r.z / r.w);
}

}
