#include "ui/ViewCanvas.h"

#include <algorithm>

#include <FL/Fl.H>
#include <FL/fl_draw.H>

namespace lab {

ViewCanvas::ViewCanvas(int x, int y, int w, int h, Mesh& mesh, Camera& camera,
                       Texture& texture)
    : Fl_Widget(x, y, w, h), mesh_(mesh), camera_(camera), texture_(texture),
      rasterizer_(),
      dragging_(false), lastX_(0), lastY_(0) {
}

void ViewCanvas::redrawView() {
    damage(FL_DAMAGE_ALL);
}

void ViewCanvas::SetChangeCallback(Fl_Callback* callback, void* data) {
    this->callback(callback, data);
}

void ViewCanvas::draw() {
    RasterImage image;
    if (!rasterizer_.Render(mesh_, camera_, w(), h(), image, &texture_)) {
        fl_color(FL_BLACK);
        fl_rectf(x(), y(), w(), h());
        return;
    }
    fl_draw_image(&image.pixels[0], x(), y(), image.width, image.height, 3);
}

int ViewCanvas::handle(int event) {
    if (event == FL_PUSH) {
        dragging_ = true;
        lastX_ = Fl::event_x();
        lastY_ = Fl::event_y();
        return 1;
    }
    if (event == FL_DRAG && dragging_) {
        const int currentX = Fl::event_x();
        const int currentY = Fl::event_y();
        camera_.yaw += static_cast<double>(currentX - lastX_) * 0.008;
        camera_.pitch += static_cast<double>(currentY - lastY_) * 0.008;
        camera_.pitch = std::max(-1.35, std::min(1.35, camera_.pitch));
        lastX_ = currentX;
        lastY_ = currentY;
        redrawView();
        do_callback();
        return 1;
    }
    if (event == FL_RELEASE && dragging_) {
        dragging_ = false;
        return 1;
    }
    if (event == FL_MOUSEWHEEL) {
        const double factor = Fl::event_dy() > 0 ? 1.1 : 0.9;
        if (camera_.perspective) {
            camera_.distance /= factor;
            camera_.distance = std::max(5.5, std::min(30.0, camera_.distance));
        } else {
            camera_.orthographicScale /= factor;
            camera_.orthographicScale =
                std::max(1.0, std::min(15.0, camera_.orthographicScale));
        }
        redrawView();
        do_callback();
        return 1;
    }
    return Fl_Widget::handle(event);
}

}
