#ifndef LABA6_CAMERA_H
#define LABA6_CAMERA_H

#include "core/Mat4.h"
#include "core/Vec3.h"

namespace lab {

struct Camera {
    Vec3 target;
    double yaw;
    double pitch;
    double distance;
    double fieldOfView;
    double orthographicScale;
    bool perspective;

    Camera();
    Mat4 View() const;
    Mat4 Projection(double aspect) const;
};

}

#endif
