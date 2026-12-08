#include "core/Rasterizer.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "core/texture.h"

namespace lab {

namespace {

struct ProjectedPoint {
    double x;
    double y;
    double depth;
    Vec3 view;
    bool valid;

    ProjectedPoint() : x(0.0), y(0.0), depth(1.0), view(), valid(false) {}
};

double EdgeFunction(double ax, double ay, double bx, double by,
                    double px, double py) {
    return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
}

unsigned char ColorChannel(double intensity, unsigned char base) {
    const double value = static_cast<double>(base) * intensity;
    return static_cast<unsigned char>(std::max(0.0, std::min(255.0, value)));
}

}

bool Rasterizer::Render(const Mesh& mesh, const Camera& camera,
                        int width, int height, RasterImage& image,
                        const ::Texture* texture) const {
    if (width <= 0 || height <= 0) {
        image.width = 0;
        image.height = 0;
        image.pixels.clear();
        return false;
    }

    image.width = width;
    image.height = height;
    image.pixels.resize(static_cast<std::size_t>(width) *
                        static_cast<std::size_t>(height) * 3);
    std::vector<double> depthBuffer(static_cast<std::size_t>(width) *
                                    static_cast<std::size_t>(height),
                                    std::numeric_limits<double>::infinity());
    for (std::size_t i = 0; i < image.pixels.size(); i += 3) {
        image.pixels[i] = 22;
        image.pixels[i + 1] = 27;
        image.pixels[i + 2] = 38;
    }

    const Mat4 view = camera.View();
    const Mat4 projection = camera.Projection(
        static_cast<double>(width) / static_cast<double>(height));
    std::vector<ProjectedPoint> projected(mesh.VertexCount());
    const std::vector<Vec3>& vertices = mesh.Vertices();

    for (std::size_t i = 0; i < vertices.size(); ++i) {
        const Vec4 viewPoint = view * Vec4(vertices[i].x, vertices[i].y,
                                           vertices[i].z, 1.0);
        projected[i].view = Vec3(viewPoint.x, viewPoint.y, viewPoint.z);
        const Vec4 clip = projection * viewPoint;
        if (clip.w <= 1e-9) {
            continue;
        }
        const double ndcX = clip.x / clip.w;
        const double ndcY = clip.y / clip.w;
        const double ndcZ = clip.z / clip.w;
        projected[i].x = (ndcX * 0.5 + 0.5) * (width - 1);
        projected[i].y = (0.5 - ndcY * 0.5) * (height - 1);
        projected[i].depth = ndcZ * 0.5 + 0.5;
        projected[i].valid = true;
    }

    const std::vector<Triangle>& triangles = mesh.Triangles();
    const Vec3 light = Normalize(Vec3(-0.4, 0.65, 1.0));
    const unsigned char baseR = 104;
    const unsigned char baseG = 177;
    const unsigned char baseB = 238;

    for (std::size_t triangleIndex = 0;
         triangleIndex < triangles.size(); ++triangleIndex) {
        const Triangle& triangle = triangles[triangleIndex];
        if (triangle.a < 0 || triangle.b < 0 || triangle.c < 0 ||
            static_cast<std::size_t>(triangle.a) >= projected.size() ||
            static_cast<std::size_t>(triangle.b) >= projected.size() ||
            static_cast<std::size_t>(triangle.c) >= projected.size()) {
            continue;
        }
        const ProjectedPoint& a = projected[static_cast<std::size_t>(triangle.a)];
        const ProjectedPoint& b = projected[static_cast<std::size_t>(triangle.b)];
        const ProjectedPoint& c = projected[static_cast<std::size_t>(triangle.c)];
        if (!a.valid || !b.valid || !c.valid) {
            continue;
        }

        const Vec3 normal = Cross(b.view - a.view, c.view - a.view);
        const Vec3 center = (a.view + b.view + c.view) * (1.0 / 3.0);
        if (Dot(normal, center * -1.0) <= 1e-10) {
            continue;
        }
        const double area = EdgeFunction(a.x, a.y, b.x, b.y, c.x, c.y);
        if (std::fabs(area) <= 1e-10) {
            continue;
        }

        const int minX = std::max(0, static_cast<int>(
            std::floor(std::min(a.x, std::min(b.x, c.x)))));
        const int maxX = std::min(width - 1, static_cast<int>(
            std::ceil(std::max(a.x, std::max(b.x, c.x)))));
        const int minY = std::max(0, static_cast<int>(
            std::floor(std::min(a.y, std::min(b.y, c.y)))));
        const int maxY = std::min(height - 1, static_cast<int>(
            std::ceil(std::max(a.y, std::max(b.y, c.y)))));
        if (minX > maxX || minY > maxY) {
            continue;
        }

        const Vec3 unitNormal = Normalize(normal);
        const double intensity = 0.22 +
            0.78 * std::max(0.0, Dot(unitNormal, light));
        for (int y = minY; y <= maxY; ++y) {
            for (int x = minX; x <= maxX; ++x) {
                const double px = x + 0.5;
                const double py = y + 0.5;
                const double w0 = EdgeFunction(b.x, b.y, c.x, c.y, px, py) / area;
                const double w1 = EdgeFunction(c.x, c.y, a.x, a.y, px, py) / area;
                const double w2 = EdgeFunction(a.x, a.y, b.x, b.y, px, py) / area;
                if (w0 < -1e-9 || w1 < -1e-9 || w2 < -1e-9) {
                    continue;
                }
                const double pixelDepth =
                    w0 * a.depth + w1 * b.depth + w2 * c.depth;
                if (pixelDepth < 0.0 || pixelDepth > 1.0) {
                    continue;
                }
                const std::size_t pixelIndex =
                    static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                    static_cast<std::size_t>(x);
                if (pixelDepth >= depthBuffer[pixelIndex]) {
                    continue;
                }
                depthBuffer[pixelIndex] = pixelDepth;

                unsigned char red = ColorChannel(intensity, baseR);
                unsigned char green = ColorChannel(intensity, baseG);
                unsigned char blue = ColorChannel(intensity, baseB);
                if (texture != 0 && texture->width > 0 && texture->height > 0 &&
                    !texture->pixels.empty()) {
                    double u = w0 * triangle.uvA.u +
                               w1 * triangle.uvB.u +
                               w2 * triangle.uvC.u;
                    double v = w0 * triangle.uvA.v +
                               w1 * triangle.uvB.v +
                               w2 * triangle.uvC.v;
                    if (camera.perspective) {
                        const double zA = -a.view.z;
                        const double zB = -b.view.z;
                        const double zC = -c.view.z;
                        if (zA <= 1e-9 || zB <= 1e-9 || zC <= 1e-9) {
                            continue;
                        }
                        const double inverseDepth =
                            w0 / zA + w1 / zB + w2 / zC;
                        if (inverseDepth <= 1e-12) {
                            continue;
                        }
                        u = (w0 * triangle.uvA.u / zA +
                             w1 * triangle.uvB.u / zB +
                             w2 * triangle.uvC.u / zC) / inverseDepth;
                        v = (w0 * triangle.uvA.v / zA +
                             w1 * triangle.uvB.v / zB +
                             w2 * triangle.uvC.v / zC) / inverseDepth;
                    }
                    u = std::max(0.0, std::min(1.0, u));
                    v = std::max(0.0, std::min(1.0, v));
                    const int textureX = static_cast<int>(
                        u * static_cast<double>(texture->width - 1));
                    const int textureY = static_cast<int>(
                        (1.0 - v) * static_cast<double>(texture->height - 1));
                    const ::Color texel = texture->getPixel(textureX, textureY);
                    red = ColorChannel(intensity, texel.r);
                    green = ColorChannel(intensity, texel.g);
                    blue = ColorChannel(intensity, texel.b);
                }

                const std::size_t colorIndex = pixelIndex * 3;
                image.pixels[colorIndex] = red;
                image.pixels[colorIndex + 1] = green;
                image.pixels[colorIndex + 2] = blue;
            }
        }
    }
    return true;
}

}
