#ifndef CLIPPING_POLYGONCLIPPER_H
#define CLIPPING_POLYGONCLIPPER_H

#include <vector>

#include "core/Geometry.h"

namespace clip {

class PolygonClipper {
public:
    static std::vector<Contour> Clip(const std::vector<Contour>& contours,
                                     const Rect& window);
    static std::vector<Contour> ClipContour(const Contour& contour,
                                            const Rect& window);
    static Rect ExpandedWindow(const Rect& window);
};

}

#endif
