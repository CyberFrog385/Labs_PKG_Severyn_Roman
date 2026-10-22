#include "ui/GridPainter.h"

#include <algorithm>
#include <cstdio>

#include <FL/Fl.H>
#include <FL/fl_draw.H>

GridPainter::GridPainter(int x, int y, int w, int h)
    : Fl_Widget(x, y, w, h, 0),
      grid_(0),
      scale_(12),
      showGrid_(true),
      showAxes_(true),
      showLabels_(true),
      hoverOutput_(0) {
}

void GridPainter::SetGrid(VirtualGrid* grid) {
    grid_ = grid;
    redraw();
}

void GridPainter::SetScale(int scale) {
    scale_ = std::max(2, scale);
    redraw();
}

void GridPainter::SetShowGrid(bool value) {
    showGrid_ = value;
    redraw();
}

void GridPainter::SetShowAxes(bool value) {
    showAxes_ = value;
    redraw();
}

void GridPainter::SetShowLabels(bool value) {
    showLabels_ = value;
    redraw();
}

void GridPainter::SetHoverOutput(Fl_Output* output) {
    hoverOutput_ = output;
}

void GridPainter::Layout(int& left, int& top, int& cell) const {
    cell = scale_;
    if (!grid_) {
        left = x();
        top = y();
        return;
    }
    const int gridWidth = grid_->Width() * cell;
    const int gridHeight = grid_->Height() * cell;
    left = x() + (w() - gridWidth) / 2;
    top = y() + (h() - gridHeight) / 2;
}

bool GridPainter::CellAt(int mx, int my, int& gx, int& gy) const {
    if (!grid_) {
        return false;
    }
    int left = 0;
    int top = 0;
    int cell = 1;
    Layout(left, top, cell);
    if (mx < left || my < top ||
        mx >= left + grid_->Width() * cell ||
        my >= top + grid_->Height() * cell) {
        return false;
    }
    const int screenColumn = (mx - left) / cell;
    const int screenRow = (my - top) / cell;
    gx = screenColumn;
    gy = grid_->Height() - 1 - screenRow;
    return gx >= 0 && gy >= 0 && gx < grid_->Width() && gy < grid_->Height();
}

void GridPainter::draw() {
    fl_color(FL_WHITE);
    fl_rectf(x(), y(), w(), h());

    if (!grid_) {
        return;
    }

    int left = 0;
    int top = 0;
    int cell = 1;
    Layout(left, top, cell);
    const int gridWidth = grid_->Width() * cell;
    const int gridHeight = grid_->Height() * cell;

    for (int gy = 0; gy < grid_->Height(); ++gy) {
        const int screenY = top + (grid_->Height() - 1 - gy) * cell;
        for (int gx = 0; gx < grid_->Width(); ++gx) {
            const double intensity = grid_->Cell(gx, gy);
            if (intensity <= 0.0) {
                continue;
            }
            int tone = static_cast<int>(255.0 * (1.0 - intensity) + 0.5);
            tone = std::max(0, std::min(255, tone));
            fl_color(fl_rgb_color(static_cast<unsigned char>(tone),
                                  static_cast<unsigned char>(tone),
                                  static_cast<unsigned char>(tone)));
            fl_rectf(left + gx * cell, screenY, cell, cell);
        }
    }

    if (showGrid_) {
        fl_color(fl_rgb_color(220, 220, 220));
        for (int gx = 0; gx <= grid_->Width(); ++gx) {
            const int px = left + gx * cell;
            fl_line(px, top, px, top + gridHeight);
        }
        for (int gy = 0; gy <= grid_->Height(); ++gy) {
            const int py = top + gy * cell;
            fl_line(left, py, left + gridWidth, py);
        }
    }

    const int originX = grid_->OriginX();
    const int originY = grid_->OriginY();
    const int axisX = left + originX * cell + cell / 2;
    const int axisY = top + (grid_->Height() - 1 - originY) * cell + cell / 2;

    if (showAxes_ && originX >= 0 && originX < grid_->Width() &&
        originY >= 0 && originY < grid_->Height()) {
        fl_color(FL_RED);
        fl_line(left, axisY, left + gridWidth, axisY);
        fl_color(FL_BLUE);
        fl_line(axisX, top, axisX, top + gridHeight);
    }

    fl_font(FL_HELVETICA, 11);
    fl_color(FL_BLACK);

    if (showLabels_) {
        const int step = cell >= 12 ? 5 : 10;
        for (int gx = 0; gx < grid_->Width(); ++gx) {
            const int worldX = gx - originX;
            if (worldX == 0 || worldX % step != 0) {
                continue;
            }
            char text[32];
            std::snprintf(text, sizeof(text), "%d", worldX);
            int textWidth = 0;
            int textHeight = 0;
            fl_measure(text, textWidth, textHeight, 0);
            fl_draw(text, left + gx * cell + cell / 2 - textWidth / 2,
                    top + gridHeight + textHeight + 2);
        }
        for (int gy = 0; gy < grid_->Height(); ++gy) {
            const int worldY = gy - originY;
            if (worldY == 0 || worldY % step != 0) {
                continue;
            }
            char text[32];
            std::snprintf(text, sizeof(text), "%d", worldY);
            int textWidth = 0;
            int textHeight = 0;
            fl_measure(text, textWidth, textHeight, 0);
            const int screenY = top + (grid_->Height() - 1 - gy) * cell;
            fl_draw(text, left - textWidth - 6, screenY + cell / 2 + textHeight / 2 - 1);
        }
        fl_draw("0", axisX + 4, axisY + 14);
    }

    fl_color(FL_BLACK);
    fl_rect(left, top, gridWidth, gridHeight);

    if (showAxes_) {
        fl_draw("x", left + gridWidth + 6, axisY + 4);
        fl_draw("y", axisX + 6, top - 5);
    }
}

int GridPainter::handle(int event) {
    if (!grid_) {
        return Fl_Widget::handle(event);
    }
    if (event == FL_MOVE || event == FL_DRAG) {
        int gx = 0;
        int gy = 0;
        if (CellAt(Fl::event_x(), Fl::event_y(), gx, gy)) {
            if (hoverOutput_) {
                char text[64];
                std::snprintf(text, sizeof(text), "(%d, %d)",
                              gx - grid_->OriginX(), gy - grid_->OriginY());
                hoverOutput_->value(text);
            }
        } else if (hoverOutput_) {
            hoverOutput_->value("-");
        }
        return 1;
    }
    if (event == FL_LEAVE) {
        if (hoverOutput_) {
            hoverOutput_->value("-");
        }
        return 1;
    }
    return Fl_Widget::handle(event);
}
