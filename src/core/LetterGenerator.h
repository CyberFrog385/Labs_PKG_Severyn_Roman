#ifndef LABA6_LETTERGENERATOR_H
#define LABA6_LETTERGENERATOR_H

#include <vector>

#include "core/Mesh.h"

namespace lab {

class LetterGenerator {
public:
    static Mesh Build();

private:
    static double SignedArea(const std::vector<Vec3>& contour);
    static bool PointInTriangle(const Vec3& p, const Vec3& a,
                                const Vec3& b, const Vec3& c);
    static std::vector<int> Triangulate(const std::vector<Vec3>& contour);
};

}

#endif
