#include "core/DetailGenerator.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "core/Random.h"

namespace lab {

namespace {

const double kPi = 3.14159265358979323846;
const int kLayerCount = 12;

double Angle(const Vec3& point) {
    double angle = std::atan2(point.y, point.x);
    if (angle < 0.0) {
        angle += 2.0 * kPi;
    }
    return angle;
}

Vec3 TransformContourPoint(const Vec3& point, double centerX, double centerY,
                           double scale, double angle, double z) {
    const double x = point.x - centerX;
    const double y = point.y - centerY;
    const double c = std::cos(angle);
    const double s = std::sin(angle);
    return Vec3(centerX + scale * (x * c - y * s),
                centerY + scale * (x * s + y * c), z);
}

const Vec3& ContourPoint(int index, const std::vector<Vec3>& outer,
                         const std::vector<Vec3>& hole) {
    return index < static_cast<int>(outer.size())
        ? outer[static_cast<std::size_t>(index)]
        : hole[static_cast<std::size_t>(index) - outer.size()];
}

Triangle::TexCoord CapUV(const Vec3& point, const DetailParams& params) {
    const double diameter = params.rOut * 2.0;
    return Triangle::TexCoord(
        (point.x - params.dx + params.rOut) / diameter,
        (point.y - params.dy + params.rOut) / diameter);
}

}

DetailParams DetailGenerator::MakeParams(std::uint32_t seed) {
    Random random(seed);
    DetailParams params;
    params.seed = seed;
    params.teeth = random.NextInt(7, 12);
    params.holeSides = random.NextInt(7, 11);
    params.rOut = random.NextRange(2.7, 3.5);
    params.rIn = params.rOut * random.NextRange(0.66, 0.78);
    params.rHole = params.rIn * random.NextRange(0.30, 0.43);
    params.dx = random.NextRange(-0.25, 0.25);
    params.dy = random.NextRange(-0.25, 0.25);
    params.height = random.NextRange(1.2, 2.4);
    params.twist = random.NextRange(-0.55, 0.55);
    params.taper = random.NextRange(0.82, 1.18);
    return params;
}

std::vector<Vec3> DetailGenerator::OuterContour(const DetailParams& params) {
    std::vector<Vec3> points;
    const int count = std::max(3, params.teeth * 2);
    points.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const double angle = 2.0 * kPi * static_cast<double>(i) /
                             static_cast<double>(count);
        const double radius = (i % 2 == 0) ? params.rOut : params.rIn;
        points.push_back(Vec3(params.dx + radius * std::cos(angle),
                              params.dy + radius * std::sin(angle), 0.0));
    }
    return points;
}

std::vector<Vec3> DetailGenerator::HoleContour(const DetailParams& params) {
    std::vector<Vec3> points;
    const int count = std::max(3, params.holeSides);
    points.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const double angle = 2.0 * kPi * static_cast<double>(i) /
                             static_cast<double>(count);
        points.push_back(Vec3(params.dx + params.rHole * std::cos(angle),
                              params.dy + params.rHole * std::sin(angle), 0.0));
    }
    return points;
}

std::vector<int> DetailGenerator::TriangulateWithHole(
    const std::vector<Vec3>& outer, const std::vector<Vec3>& hole) {
    std::vector<int> triangles;
    if (outer.size() < 3 || hole.size() < 3) {
        return triangles;
    }

    std::size_t outerIndex = 0;
    std::size_t holeIndex = 0;
    while (outerIndex < outer.size() || holeIndex < hole.size()) {
        const double nextOuterAngle = outerIndex < outer.size()
            ? (outerIndex + 1 < outer.size()
                   ? Angle(outer[outerIndex + 1])
                   : 2.0 * kPi)
            : std::numeric_limits<double>::infinity();
        const double nextHoleAngle = holeIndex < hole.size()
            ? (holeIndex + 1 < hole.size()
                   ? Angle(hole[holeIndex + 1])
                   : 2.0 * kPi)
            : std::numeric_limits<double>::infinity();
        const int currentOuter = static_cast<int>(outerIndex % outer.size());
        const int currentHole = static_cast<int>(holeIndex % hole.size());
        const int holeOffset = static_cast<int>(outer.size());

        if (std::fabs(nextOuterAngle - nextHoleAngle) <= 1e-10) {
            const int nextOuter = static_cast<int>((outerIndex + 1) % outer.size());
            const int nextHole = holeOffset +
                static_cast<int>((holeIndex + 1) % hole.size());
            triangles.push_back(currentOuter);
            triangles.push_back(nextOuter);
            triangles.push_back(nextHole);
            triangles.push_back(currentOuter);
            triangles.push_back(nextHole);
            triangles.push_back(holeOffset + currentHole);
            ++outerIndex;
            ++holeIndex;
        } else if (nextOuterAngle < nextHoleAngle) {
            const int nextOuter = static_cast<int>((outerIndex + 1) % outer.size());
            triangles.push_back(currentOuter);
            triangles.push_back(nextOuter);
            triangles.push_back(holeOffset + currentHole);
            ++outerIndex;
        } else {
            const int nextHole = holeOffset +
                static_cast<int>((holeIndex + 1) % hole.size());
            triangles.push_back(currentOuter);
            triangles.push_back(nextHole);
            triangles.push_back(holeOffset + currentHole);
            ++holeIndex;
        }
    }
    return triangles;
}

Mesh DetailGenerator::Build(const DetailParams& params) {
    const std::vector<Vec3> outer = OuterContour(params);
    const std::vector<Vec3> hole = HoleContour(params);
    const std::vector<int> capTriangles = TriangulateWithHole(outer, hole);
    const std::size_t ringSize = outer.size() + hole.size();

    Mesh mesh;
    for (int layer = 0; layer <= kLayerCount; ++layer) {
        const double t = static_cast<double>(layer) /
                         static_cast<double>(kLayerCount);
        const double z = (t - 0.5) * params.height;
        const double scale = 1.0 + (params.taper - 1.0) * t;
        const double angle = params.twist * t;
        for (std::size_t i = 0; i < outer.size(); ++i) {
            mesh.AddVertex(TransformContourPoint(outer[i], params.dx, params.dy,
                                                 scale, angle, z));
        }
        for (std::size_t i = 0; i < hole.size(); ++i) {
            mesh.AddVertex(TransformContourPoint(hole[i], params.dx, params.dy,
                                                 scale, angle, z));
        }
    }

    for (std::size_t i = 0; i + 2 < capTriangles.size(); i += 3) {
        const int a = capTriangles[i];
        const int b = capTriangles[i + 1];
        const int c = capTriangles[i + 2];
        const int topOffset = static_cast<int>(kLayerCount * ringSize);
        const Triangle::TexCoord uvA = CapUV(ContourPoint(a, outer, hole), params);
        const Triangle::TexCoord uvB = CapUV(ContourPoint(b, outer, hole), params);
        const Triangle::TexCoord uvC = CapUV(ContourPoint(c, outer, hole), params);
        mesh.AddTriangle(a, c, b, uvA, uvC, uvB);
        mesh.AddTriangle(topOffset + a, topOffset + b, topOffset + c,
                         uvA, uvB, uvC);
    }

    for (int layer = 0; layer < kLayerCount; ++layer) {
        const int lower = static_cast<int>(static_cast<std::size_t>(layer) * ringSize);
        const int upper = static_cast<int>(static_cast<std::size_t>(layer + 1) * ringSize);
        for (std::size_t i = 0; i < outer.size(); ++i) {
            const int next = static_cast<int>((i + 1) % outer.size());
            const int a = lower + static_cast<int>(i);
            const int b = lower + next;
            const int c = upper + next;
            const int d = upper + static_cast<int>(i);
            const double u0 = static_cast<double>(i) / outer.size();
            const double u1 = static_cast<double>(i + 1) / outer.size();
            const double v0 = static_cast<double>(layer) / kLayerCount;
            const double v1 = static_cast<double>(layer + 1) / kLayerCount;
            const Triangle::TexCoord uvA(u0, v0);
            const Triangle::TexCoord uvB(u1, v0);
            const Triangle::TexCoord uvC(u1, v1);
            const Triangle::TexCoord uvD(u0, v1);
            mesh.AddTriangle(a, b, c, uvA, uvB, uvC);
            mesh.AddTriangle(a, c, d, uvA, uvC, uvD);
        }
        const int holeOffset = static_cast<int>(outer.size());
        for (std::size_t i = 0; i < hole.size(); ++i) {
            const int next = static_cast<int>((i + 1) % hole.size());
            const int a = lower + holeOffset + static_cast<int>(i);
            const int b = lower + holeOffset + next;
            const int c = upper + holeOffset + next;
            const int d = upper + holeOffset + static_cast<int>(i);
            const double u0 = static_cast<double>(i) / hole.size();
            const double u1 = static_cast<double>(i + 1) / hole.size();
            const double v0 = static_cast<double>(layer) / kLayerCount;
            const double v1 = static_cast<double>(layer + 1) / kLayerCount;
            const Triangle::TexCoord uvA(u0, v0);
            const Triangle::TexCoord uvB(u1, v0);
            const Triangle::TexCoord uvC(u1, v1);
            const Triangle::TexCoord uvD(u0, v1);
            mesh.AddTriangle(a, c, b, uvA, uvC, uvB);
            mesh.AddTriangle(a, d, c, uvA, uvD, uvC);
        }
    }
    return mesh;
}

}
