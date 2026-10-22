#ifndef LABA4_VIRTUALGRID_H
#define LABA4_VIRTUALGRID_H

#include <cstddef>
#include <vector>

#include "core/IRasterTarget.h"

class VirtualGrid : public IRasterTarget {
public:
    VirtualGrid(int width = 61, int height = 45, int originX = 30, int originY = 22);

    void Resize(int width, int height, int originX, int originY);
    void Clear();

    int Width() const { return width_; }
    int Height() const { return height_; }
    int OriginX() const { return originX_; }
    int OriginY() const { return originY_; }

    int GridX(int x) const { return x + originX_; }
    int GridY(int y) const { return y + originY_; }
    bool InsideWorld(int x, int y) const;
    bool InsideGrid(int gx, int gy) const;
    bool IsWorldSet(int x, int y) const;

    double Cell(int gx, int gy) const;
    double WorldCell(int x, int y) const;

    void SetPixel(int x, int y, double intensity) override {
        if (intensity <= 0.0) {
            return;
        }
        const int gx = x + originX_;
        const int gy = y + originY_;
        if (gx < 0 || gy < 0 || gx >= width_ || gy >= height_) {
            return;
        }
        double& cell = cells_[static_cast<std::size_t>(gy) * static_cast<std::size_t>(width_) +
                               static_cast<std::size_t>(gx)];
        if (intensity > cell) {
            cell = intensity > 1.0 ? 1.0 : intensity;
        }
    }

private:
    std::size_t Index(int gx, int gy) const;

    int width_;
    int height_;
    int originX_;
    int originY_;
    std::vector<double> cells_;
};

#endif
