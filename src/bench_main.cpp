#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>

#include "core/Camera.h"
#include "core/DetailGenerator.h"
#include "core/Mesh.h"
#include "core/Rasterizer.h"

namespace {

bool SameMesh(const lab::Mesh& a, const lab::Mesh& b) {
    if (a.VertexCount() != b.VertexCount() ||
        a.TriangleCount() != b.TriangleCount()) {
        return false;
    }
    for (std::size_t i = 0; i < a.VertexCount(); ++i) {
        const lab::Vec3& p = a.Vertices()[i];
        const lab::Vec3& q = b.Vertices()[i];
        if (std::fabs(p.x - q.x) > 1e-12 ||
            std::fabs(p.y - q.y) > 1e-12 ||
            std::fabs(p.z - q.z) > 1e-12) {
            return false;
        }
    }
    for (std::size_t i = 0; i < a.TriangleCount(); ++i) {
        const lab::Triangle& p = a.Triangles()[i];
        const lab::Triangle& q = b.Triangles()[i];
        if (p.a != q.a || p.b != q.b || p.c != q.c) {
            return false;
        }
    }
    return true;
}

bool HasVisiblePixels(const lab::RasterImage& image) {
    std::size_t coloredPixels = 0;
    for (std::size_t i = 0; i + 2 < image.pixels.size(); i += 3) {
        if (image.pixels[i] != 22 || image.pixels[i + 1] != 27 ||
            image.pixels[i + 2] != 38) {
            ++coloredPixels;
        }
    }
    return coloredPixels >= 100u;
}

bool SelfTest() {
    const lab::DetailParams params = lab::DetailGenerator::MakeParams(42u);
    const lab::Mesh mesh = lab::DetailGenerator::Build(params);
    const lab::Mesh sameMesh = lab::DetailGenerator::Build(
        lab::DetailGenerator::MakeParams(42u));
    if (!SameMesh(mesh, sameMesh) ||
        mesh.VertexCount() == 0 ||
        mesh.TriangleCount() == 0 ||
        mesh.Euler() != 0 ||
        mesh.Area() <= 0.0 ||
        mesh.Volume() <= 0.0) {
        return false;
    }

    for (std::uint32_t seed = 0; seed < 32u; ++seed) {
        const lab::Mesh generated = lab::DetailGenerator::Build(
            lab::DetailGenerator::MakeParams(seed));
        if (generated.Euler() != 0 || generated.Volume() <= 0.0 ||
            generated.Area() <= 0.0) {
            return false;
        }
    }

    lab::Camera camera;
    lab::Rasterizer rasterizer;
    lab::RasterImage image;
    if (!rasterizer.Render(mesh, camera, 320, 240, image) ||
        image.pixels.size() != 320u * 240u * 3u ||
        !HasVisiblePixels(image)) {
        return false;
    }
    camera.perspective = false;
    if (!rasterizer.Render(mesh, camera, 320, 240, image) ||
        !HasVisiblePixels(image)) {
        return false;
    }
    return true;
}

}

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) != "--self-test") {
        std::cerr << "Использование: Laba6Bench [--self-test]\n";
        return 1;
    }
    if (!SelfTest()) {
        std::cerr << "Ошибка самопроверки\n";
        return 1;
    }
    std::cout << "OK: самопроверка пройдена\n";
    return 0;
}
