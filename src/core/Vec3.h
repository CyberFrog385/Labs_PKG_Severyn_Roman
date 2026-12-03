#ifndef LABA6_VEC3_H
#define LABA6_VEC3_H

#include <cmath>

namespace lab {

struct Vec3 {
    double x;
    double y;
    double z;

    Vec3() : x(0.0), y(0.0), z(0.0) {}
    Vec3(double ax, double ay, double az) : x(ax), y(ay), z(az) {}
};

inline Vec3 operator+(const Vec3& a, const Vec3& b) {
    return Vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

inline Vec3 operator-(const Vec3& a, const Vec3& b) {
    return Vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

inline Vec3 operator*(const Vec3& a, double k) {
    return Vec3(a.x * k, a.y * k, a.z * k);
}

inline double Dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 Cross(const Vec3& a, const Vec3& b) {
    return Vec3(a.y * b.z - a.z * b.y,
                a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x);
}

inline double Length(const Vec3& a) {
    return std::sqrt(Dot(a, a));
}

inline Vec3 Normalize(const Vec3& a) {
    const double len = Length(a);
    if (len < 1e-12) {
        return Vec3(0.0, 0.0, 0.0);
    }
    return a * (1.0 / len);
}

}

#endif
