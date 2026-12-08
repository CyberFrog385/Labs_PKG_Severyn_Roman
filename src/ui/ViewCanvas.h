#ifndef LABA6_VIEWCANVAS_H
#define LABA6_VIEWCANVAS_H

#include <FL/Fl_Widget.H>

#include "core/Camera.h"
#include "core/Mesh.h"
#include "core/Rasterizer.h"
#include "core/texture.h"

namespace lab {

class ViewCanvas : public Fl_Widget {
public:
    ViewCanvas(int x, int y, int w, int h, Mesh& mesh, Camera& camera,
               Texture& texture);
    void redrawView();
    void SetChangeCallback(Fl_Callback* callback, void* data);

protected:
    void draw();
    int handle(int event);

private:
    Mesh& mesh_;
    Camera& camera_;
    Texture& texture_;
    Rasterizer rasterizer_;
    bool dragging_;
    int lastX_;
    int lastY_;
};

}

#endif
