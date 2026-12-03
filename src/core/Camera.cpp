#include "core/Camera.h"

#include <cmath>

namespace lab {

namespace {

const double kPi = 3.14159265358979323846;
const double kNear = 0.1;
const double kFar = 100.0;

}

Camera::Camera()
    : target(), yaw(0.0), pitch(0.3), distance(12.0),
      fieldOfView(45.0 * kPi / 180.0), orthographicScale(5.2),
      perspective(true) {
}

Mat4 Camera::View() const {
    const double horizontal = distance * std::cos(pitch);
    const Vec3 eye(target.x + horizontal * std::sin(yaw),
                   target.y + distance * std::sin(pitch),
                   target.z + horizontal * std::cos(yaw));
    return Mat4::LookAt(eye, target, Vec3(0.0, 1.0, 0.0));
}

Mat4 Camera::Projection(double aspect) const {
    if (aspect <= 0.0) {
        aspect = 1.0;
    }
    if (perspective) {
        return Mat4::Perspective(fieldOfView, aspect, kNear, kFar);
    }

    Mat4 result = Mat4::Identity();
    result.m[0][0] = 1.0 / (orthographicScale * aspect);
    result.m[1][1] = 1.0 / orthographicScale;
    result.m[2][2] = -2.0 / (kFar - kNear);
    result.m[2][3] = -(kFar + kNear) / (kFar - kNear);
    return result;
}

}
