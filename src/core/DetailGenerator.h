#ifndef LABA6_DETAILGENERATOR_H
#define LABA6_DETAILGENERATOR_H

#include <cstdint>
#include <vector>

#include "core/Mesh.h"
#include "core/Vec3.h"

namespace lab {

struct DetailParams {
    std::uint32_t seed;
    int teeth;
    int holeSides;
    double rOut;
    double rIn;
    double rHole;
    double dx;
    double dy;
    double height;
    double twist;
    double taper;
};

class DetailGenerator {
public:
    static DetailParams MakeParams(std::uint32_t seed);
    static Mesh Build(const DetailParams& params);

private:
    static std::vector<Vec3> OuterContour(const DetailParams& params);
    static std::vector<Vec3> HoleContour(const DetailParams& params);
    static std::vector<int> TriangulateWithHole(const std::vector<Vec3>& outer,
                                                const std::vector<Vec3>& hole);
};

}

#endif
