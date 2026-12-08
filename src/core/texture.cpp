//
// Created by Roman Severyn on 04.12.2026.
//

#include "texture.h"

#include <cstdint>
#include <iostream>
#include <fstream>
#include <limits>

namespace {

std::uint16_t ReadLE16(const unsigned char* data) {
    return static_cast<std::uint16_t>(data[0]) |
           (static_cast<std::uint16_t>(data[1]) << 8);
}

std::uint32_t ReadLE32(const unsigned char* data) {
    return static_cast<std::uint32_t>(data[0]) |
           (static_cast<std::uint32_t>(data[1]) << 8) |
           (static_cast<std::uint32_t>(data[2]) << 16) |
           (static_cast<std::uint32_t>(data[3]) << 24);
}

}

bool Texture::load(const char* filename) {
    width = 0;
    height = 0;
    channels = 3;
    pixels.clear();

    if (!filename || !*filename) {
        return false;
    }

    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Ошибка загрузки: " << filename << "\n";
        return false;
    }

    unsigned char header[54] = {};
    if (!file.read(reinterpret_cast<char*>(header), sizeof(header))) {
        std::cerr << "Повреждённый BMP-заголовок: " << filename << "\n";
        return false;
    }

    if (header[0] != 'B' || header[1] != 'M') {
        std::cerr << "Неверный формат (нужен BMP): " << filename << "\n";
        return false;
    }

    const std::uint32_t dataOffset = ReadLE32(&header[10]);
    const std::uint32_t dibSize = ReadLE32(&header[14]);
    const std::int32_t bmpWidth = static_cast<std::int32_t>(ReadLE32(&header[18]));
    const std::int32_t signedHeight = static_cast<std::int32_t>(ReadLE32(&header[22]));
    const std::uint16_t planes = ReadLE16(&header[26]);
    const std::uint16_t bpp = ReadLE16(&header[28]);
    const std::uint32_t compression = ReadLE32(&header[30]);

    if (dibSize < 40 || dataOffset < 54 ||
        dibSize > dataOffset - 14 || planes != 1 ||
        bpp != 24 || compression != 0) {
        std::cerr << "Поддерживаются только 24-битные BMP: " << filename << "\n";
        return false;
    }

    if (bmpWidth <= 0 || signedHeight == 0) {
        std::cerr << "Некорректный размер BMP: " << filename << "\n";
        return false;
    }

    const std::int64_t absHeight = signedHeight < 0
        ? -static_cast<std::int64_t>(signedHeight)
        : static_cast<std::int64_t>(signedHeight);
    const std::size_t bmpWidthSize = static_cast<std::size_t>(bmpWidth);
    const std::size_t bmpHeightSize = static_cast<std::size_t>(absHeight);
    if (bmpWidthSize > 8192 || bmpHeightSize > 8192 ||
        bmpWidthSize > std::numeric_limits<std::size_t>::max() / 3) {
        std::cerr << "Слишком большой BMP: " << filename << "\n";
        return false;
    }

    const std::size_t rowSize = bmpWidthSize * 3;
    if (bmpHeightSize > std::numeric_limits<std::size_t>::max() / rowSize) {
        std::cerr << "Слишком большой BMP: " << filename << "\n";
        return false;
    }
    const std::size_t imageSize = rowSize * bmpHeightSize;
    const std::size_t rowPadded = (rowSize + 3) & ~static_cast<std::size_t>(3);
    std::vector<unsigned char> rowData(rowPadded);
    std::vector<unsigned char> decoded(imageSize);
    const bool topDown = signedHeight < 0;

    file.seekg(static_cast<std::streamoff>(dataOffset), std::ios::beg);
    if (!file) {
        std::cerr << "Не удалось прочитать данные BMP: " << filename << "\n";
        return false;
    }

    for (std::size_t y = 0; y < bmpHeightSize; ++y) {
        if (!file.read(reinterpret_cast<char*>(rowData.data()),
                       static_cast<std::streamsize>(rowPadded))) {
            std::cerr << "Обрезанные данные BMP: " << filename << "\n";
            return false;
        }
        const std::size_t targetY = topDown ? y : bmpHeightSize - 1 - y;

        for (std::size_t x = 0; x < bmpWidthSize; ++x) {
            const std::size_t srcIndex = x * 3;
            const std::size_t dstIndex = (targetY * bmpWidthSize + x) * 3;
            decoded[dstIndex] = rowData[srcIndex + 2];
            decoded[dstIndex + 1] = rowData[srcIndex + 1];
            decoded[dstIndex + 2] = rowData[srcIndex];
        }
    }

    width = bmpWidth;
    height = static_cast<int>(bmpHeightSize);
    pixels.swap(decoded);
    return true;
}

Color Texture::getPixel(int x, int y) const {
    if (pixels.empty() || width <= 0 || height <= 0) {
        return {0, 0, 0};
    }

    x = ((x % width) + width) % width;
    y = ((y % height) + height) % height;

    const std::size_t index =
        (static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
         static_cast<std::size_t>(x)) * 3;
    return { pixels[index], pixels[index + 1], pixels[index + 2] };
}
