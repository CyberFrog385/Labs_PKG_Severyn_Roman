#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>

#include "core/Camera.h"
#include "core/DetailGenerator.h"
#include "core/LetterGenerator.h"
#include "core/Mesh.h"
#include "core/Rasterizer.h"
#include "core/Scene3D.h"
#include "core/texture.h"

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
        if (std::fabs(p.uvA.u - q.uvA.u) > 1e-12 ||
            std::fabs(p.uvA.v - q.uvA.v) > 1e-12 ||
            std::fabs(p.uvB.u - q.uvB.u) > 1e-12 ||
            std::fabs(p.uvB.v - q.uvB.v) > 1e-12 ||
            std::fabs(p.uvC.u - q.uvC.u) > 1e-12 ||
            std::fabs(p.uvC.v - q.uvC.v) > 1e-12) {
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

    const lab::Mesh letter = lab::LetterGenerator::Build();
    if (letter.VertexCount() == 0 || letter.TriangleCount() == 0 ||
        letter.Euler() != 2 || letter.Volume() <= 0.0 ||
        letter.Area() <= 0.0) {
        return false;
    }

    lab::Scene3D scene;
    scene.SetVariant(lab::SCENE_LETTER_C, 42u);
    if (scene.Variant() != lab::SCENE_LETTER_C ||
        scene.Model().Euler() != 2) {
        return false;
    }
    scene.SetVariant(lab::SCENE_RANDOM_DETAIL, 42u);
    if (scene.Variant() != lab::SCENE_RANDOM_DETAIL ||
        !SameMesh(scene.Model(), mesh)) {
        return false;
    }

    lab::Camera camera;
    lab::Rasterizer rasterizer;
    lab::RasterImage image;
    if (!rasterizer.Render(mesh, camera, 320, 240, image) ||
        image.pixels.size() != 320u * 240u * 3u ||
        !HasVisiblePixels(image)) {
        return false;
    }
    if (!rasterizer.Render(letter, camera, 320, 240, image) ||
        !HasVisiblePixels(image)) {
        return false;
    }
    camera.perspective = false;
    if (!rasterizer.Render(mesh, camera, 320, 240, image) ||
        !HasVisiblePixels(image)) {
        return false;
    }
    Texture texture;
    std::ifstream textureFile("res/texture.bmp", std::ios::binary);
    if (textureFile.good()) {
        if (!texture.load("res/texture.bmp") ||
            !rasterizer.Render(mesh, camera, 320, 240, image, &texture) ||
            !HasVisiblePixels(image) ||
            !rasterizer.Render(letter, camera, 320, 240, image, &texture) ||
            !HasVisiblePixels(image)) {
            return false;
        }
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
