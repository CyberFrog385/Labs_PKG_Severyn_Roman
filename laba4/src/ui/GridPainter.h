#ifndef LABA4_GRIDPAINTER_H
#define LABA4_GRIDPAINTER_H

#include <FL/Fl_Output.H>
#include <FL/Fl_Widget.H>

#include "core/VirtualGrid.h"

class GridPainter : public Fl_Widget {
public:
    GridPainter(int x, int y, int w, int h);

    void SetGrid(VirtualGrid* grid);
    void SetScale(int scale);
    int Scale() const { return scale_; }
    void SetShowGrid(bool value);
    void SetShowAxes(bool value);
    void SetShowLabels(bool value);
    void SetHoverOutput(Fl_Output* output);

    void draw() override;
    int handle(int event) override;

private:
    void Layout(int& left, int& top, int& cell) const;
    bool CellAt(int mx, int my, int& gx, int& gy) const;

    VirtualGrid* grid_;
    int scale_;
    bool showGrid_;
    bool showAxes_;
    bool showLabels_;
    Fl_Output* hoverOutput_;
};

#endif
