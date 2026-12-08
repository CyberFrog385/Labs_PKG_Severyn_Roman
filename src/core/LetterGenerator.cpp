#include "core/LetterGenerator.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace lab {

namespace {

const double kPi = 3.14159265358979323846;
const double kOuterRadius = 3.2;
const double kInnerRadius = 1.65;
const double kDepth = 1.2;
const int kArcSegments = 16;
const double kEpsilon = 1e-10;

double Cross2D(const Vec3& a, const Vec3& b, const Vec3& c) {
    return (b.x - a.x) * (c.y - a.y) -
           (b.y - a.y) * (c.x - a.x);
}

Triangle::TexCoord CapUV(const Vec3& point) {
    return Triangle::TexCoord(
        (point.x + kOuterRadius) / (2.0 * kOuterRadius),
        (point.y + kOuterRadius) / (2.0 * kOuterRadius));
}

}

double LetterGenerator::SignedArea(const std::vector<Vec3>& contour) {
    double area = 0.0;
    for (std::size_t i = 0; i < contour.size(); ++i) {
        const Vec3& a = contour[i];
        const Vec3& b = contour[(i + 1) % contour.size()];
        area += a.x * b.y - b.x * a.y;
    }
    return area * 0.5;
}

bool LetterGenerator::PointInTriangle(const Vec3& p, const Vec3& a,
                                      const Vec3& b, const Vec3& c) {
    return Cross2D(a, b, p) >= -kEpsilon &&
           Cross2D(b, c, p) >= -kEpsilon &&
           Cross2D(c, a, p) >= -kEpsilon;
}

std::vector<int> LetterGenerator::Triangulate(
    const std::vector<Vec3>& contour) {
    std::vector<int> triangles;
    if (contour.size() < 3) {
        return triangles;
    }

    std::vector<int> ring;
    ring.reserve(contour.size());
    for (std::size_t i = 0; i < contour.size(); ++i) {
        ring.push_back(static_cast<int>(i));
    }
    if (SignedArea(contour) < 0.0) {
        std::reverse(ring.begin(), ring.end());
    }

    std::size_t attempts = 0;
    const std::size_t maxAttempts = contour.size() * contour.size();
    while (ring.size() > 3 && attempts < maxAttempts) {
        bool clipped = false;
        for (std::size_t i = 0; i < ring.size(); ++i) {
            const std::size_t prev = (i + ring.size() - 1) % ring.size();
            const std::size_t next = (i + 1) % ring.size();
            const int a = ring[prev];
            const int b = ring[i];
            const int c = ring[next];
            if (Cross2D(contour[a], contour[b], contour[c]) <= kEpsilon) {
                continue;
            }

            bool containsVertex = false;
            for (std::size_t j = 0; j < ring.size(); ++j) {
                const int point = ring[j];
                if (point == a || point == b || point == c) {
                    continue;
                }
                if (PointInTriangle(contour[point], contour[a],
                                    contour[b], contour[c])) {
                    containsVertex = true;
                    break;
                }
            }
            if (containsVertex) {
                continue;
            }

            triangles.push_back(a);
            triangles.push_back(b);
            triangles.push_back(c);
            ring.erase(ring.begin() + static_cast<std::ptrdiff_t>(i));
            clipped = true;
            break;
        }
        if (!clipped) {
            triangles.clear();
            return triangles;
        }
        ++attempts;
    }

    if (ring.size() == 3) {
        triangles.push_back(ring[0]);
        triangles.push_back(ring[1]);
        triangles.push_back(ring[2]);
    }
    return triangles;
}

Mesh LetterGenerator::Build() {
    std::vector<Vec3> contour;
    contour.reserve(2 * (kArcSegments + 1));

    for (int i = 0; i <= kArcSegments; ++i) {
        const double degrees = 50.0 + 260.0 * i / kArcSegments;
        const double angle = degrees * kPi / 180.0;
        contour.push_back(Vec3(kOuterRadius * std::cos(angle),
                               kOuterRadius * std::sin(angle), 0.0));
    }
    for (int i = kArcSegments; i >= 0; --i) {
        const double degrees = 50.0 + 260.0 * i / kArcSegments;
        const double angle = degrees * kPi / 180.0;
        contour.push_back(Vec3(kInnerRadius * std::cos(angle),
                               kInnerRadius * std::sin(angle), 0.0));
    }

    const std::vector<int> capTriangles = Triangulate(contour);
    Mesh mesh;
    if (capTriangles.empty()) {
        return mesh;
    }

    for (std::size_t i = 0; i < contour.size(); ++i) {
        mesh.AddVertex(Vec3(contour[i].x, contour[i].y, -kDepth * 0.5));
    }
    for (std::size_t i = 0; i < contour.size(); ++i) {
        mesh.AddVertex(Vec3(contour[i].x, contour[i].y, kDepth * 0.5));
    }

    const int topOffset = static_cast<int>(contour.size());
    for (std::size_t i = 0; i + 2 < capTriangles.size(); i += 3) {
        const int a = capTriangles[i];
        const int b = capTriangles[i + 1];
        const int c = capTriangles[i + 2];
        const Triangle::TexCoord uvA = CapUV(contour[a]);
        const Triangle::TexCoord uvB = CapUV(contour[b]);
        const Triangle::TexCoord uvC = CapUV(contour[c]);
        mesh.AddTriangle(a, c, b, uvA, uvC, uvB);
        mesh.AddTriangle(topOffset + a, topOffset + b, topOffset + c,
                         uvA, uvB, uvC);
    }

    for (std::size_t i = 0; i < contour.size(); ++i) {
        const std::size_t next = (i + 1) % contour.size();
        const int a = static_cast<int>(i);
        const int b = static_cast<int>(next);
        const int c = topOffset + b;
        const int d = topOffset + a;
        const double u0 = static_cast<double>(i) / contour.size();
        const double u1 = static_cast<double>(i + 1) / contour.size();
        const Triangle::TexCoord uvA(u0, 0.0);
        const Triangle::TexCoord uvB(u1, 0.0);
        const Triangle::TexCoord uvC(u1, 1.0);
        const Triangle::TexCoord uvD(u0, 1.0);
        mesh.AddTriangle(a, b, c, uvA, uvB, uvC);
        mesh.AddTriangle(a, c, d, uvA, uvC, uvD);
    }
    return mesh;
}

}
