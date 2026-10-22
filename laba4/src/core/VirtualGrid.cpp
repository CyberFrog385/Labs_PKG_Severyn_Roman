#include "core/VirtualGrid.h"

#include <algorithm>

VirtualGrid::VirtualGrid(int width, int height, int originX, int originY)
    : width_(width > 0 ? width : 1),
      height_(height > 0 ? height : 1),
      originX_(originX),
      originY_(originY),
      cells_(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_), 0.0) {
}

void VirtualGrid::Resize(int width, int height, int originX, int originY) {
    width_ = width > 0 ? width : 1;
    height_ = height > 0 ? height : 1;
    originX_ = originX;
    originY_ = originY;
    cells_.assign(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_), 0.0);
}

void VirtualGrid::Clear() {
    std::fill(cells_.begin(), cells_.end(), 0.0);
}

bool VirtualGrid::InsideWorld(int x, int y) const {
    return InsideGrid(GridX(x), GridY(y));
}

bool VirtualGrid::InsideGrid(int gx, int gy) const {
    return gx >= 0 && gy >= 0 && gx < width_ && gy < height_;
}

bool VirtualGrid::IsWorldSet(int x, int y) const {
    return WorldCell(x, y) > 0.0;
}

std::size_t VirtualGrid::Index(int gx, int gy) const {
    return static_cast<std::size_t>(gy) * static_cast<std::size_t>(width_) +
           static_cast<std::size_t>(gx);
}

double VirtualGrid::Cell(int gx, int gy) const {
    if (!InsideGrid(gx, gy)) {
        return 0.0;
    }
    return cells_[Index(gx, gy)];
}

double VirtualGrid::WorldCell(int x, int y) const {
    return Cell(GridX(x), GridY(y));
}
