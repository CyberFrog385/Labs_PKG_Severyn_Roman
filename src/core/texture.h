//
// Created by Roman Severyn on 04.12.2026.
//

#ifndef LABA6_TEXTURE_H
#define LABA6_TEXTURE_H

#include <vector>

struct Color {
    unsigned char r, g, b;
};

class Texture {
public:
    int width = 0;
    int height = 0;
    int channels = 3;

    std::vector<unsigned char> pixels;

    bool load(const char* filename);
    Color getPixel(int x, int y) const;
};

#endif //LABA6_TEXTURE_H


//24-битный bmp