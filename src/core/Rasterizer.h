#ifndef LABA6_RASTERIZER_H
#define LABA6_RASTERIZER_H

#include <vector>

#include "core/Camera.h"
#include "core/Mesh.h"

class Texture;

namespace lab {

struct RasterImage {
    int width;
    int height;
    std::vector<unsigned char> pixels;

    RasterImage() : width(0), height(0), pixels() {}
};

class Rasterizer {
public:
    bool Render(const Mesh& mesh, const Camera& camera,
                int width, int height, RasterImage& image,
                const ::Texture* texture = 0) const;
};

}

#endif
