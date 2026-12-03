#include "ui/MainWindow.h"

#include <cmath>
#include <ctime>

#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Value_Slider.H>
#include <FL/Fl_Box.H>

#include "ui/InfoPanel.h"
#include "ui/ViewCanvas.h"

namespace lab {

namespace {

const double kPi = 3.14159265358979323846;

Fl_Value_Slider* AddSlider(int x, int y, int w, const char* label,
                           double minValue, double maxValue, double value,
                           Fl_Callback* callback, void* data) {
    Fl_Value_Slider* slider = new Fl_Value_Slider(x, y, w, 46, label);
    slider->type(FL_HOR_NICE_SLIDER);
    slider->bounds(minValue, maxValue);
    slider->value(value);
    slider->step(1);
    slider->callback(callback, data);
    return slider;
}

}

MainWindow::MainWindow()
    : MainWindow(static_cast<std::uint32_t>(std::time(0))) {
}

MainWindow::MainWindow(std::uint32_t seed)
    : Fl_Double_Window(1080, 720, "Laba6 — случайная 3D-деталь"),
      scene_(), camera_(),
      seed_(seed),
      canvas_(0), info_(0), projection_(0), yaw_(0), pitch_(0),
      zoom_(0), fov_(0) {
    begin();
    color(FL_BACKGROUND_COLOR);

    canvas_ = new ViewCanvas(0, 0, 760, 720, scene_.Model(), camera_);
    canvas_->SetChangeCallback(CanvasCallback, this);
    canvas_->box(FL_FLAT_BOX);
    canvas_->color(fl_rgb_color(22, 27, 38));

    Fl_Box* heading = new Fl_Box(780, 14, 280, 30, "Случайная 3D-деталь");
    heading->labelfont(FL_BOLD);
    heading->labelsize(18);
    heading->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    Fl_Button* regenerate = new Fl_Button(780, 52, 280, 34, "Создать новую деталь");
    regenerate->callback(RegenerateCallback, this);

    Fl_Box* projectionLabel = new Fl_Box(780, 92, 280, 18, "Проекция");
    projectionLabel->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    projection_ = new Fl_Choice(780, 110, 280, 30);
    projection_->add("Перспективная");
    projection_->add("Ортографическая");
    projection_->value(0);
    projection_->callback(SettingsCallback, this);

    yaw_ = AddSlider(780, 168, 280, "Поворот вокруг Y", -180.0, 180.0, 0.0,
                     SettingsCallback, this);
    pitch_ = AddSlider(780, 228, 280, "Поворот вокруг X", -75.0, 75.0, 17.0,
                       SettingsCallback, this);
    zoom_ = AddSlider(780, 288, 280, "Масштаб", 0.5, 2.0, 1.0,
                      SettingsCallback, this);
    zoom_->step(0.05);
    fov_ = AddSlider(780, 348, 280, "Угол перспективы", 25.0, 85.0, 45.0,
                     SettingsCallback, this);
    fov_->step(1.0);

    info_ = new InfoPanel(780, 414, 280, 252);
    Fl_Box* help = new Fl_Box(
        780, 674, 280, 38,
        "Перетаскивайте мышью для вращения.\nКолесо мыши меняет масштаб.");
    help->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    help->labelsize(13);

    end();
    resizable(canvas_);
    scene_.Regenerate(seed_);
    info_->Show(scene_.Parameters(), scene_.Model());
    UpdateSettings();
}

void MainWindow::RegenerateCallback(Fl_Widget*, void* data) {
    static_cast<MainWindow*>(data)->Regenerate();
}

void MainWindow::SettingsCallback(Fl_Widget*, void* data) {
    static_cast<MainWindow*>(data)->UpdateSettings();
}

void MainWindow::CanvasCallback(Fl_Widget*, void* data) {
    static_cast<MainWindow*>(data)->UpdateRotationSliders();
}

void MainWindow::Regenerate() {
    seed_ += 0x9E3779B9u;
    scene_.Regenerate(seed_);
    info_->Show(scene_.Parameters(), scene_.Model());
    canvas_->redrawView();
}

void MainWindow::UpdateRotationSliders() {
    yaw_->value(camera_.yaw * 180.0 / kPi);
    pitch_->value(camera_.pitch * 180.0 / kPi);
    zoom_->value(camera_.perspective
        ? 12.0 / camera_.distance
        : 5.2 / camera_.orthographicScale);
}

void MainWindow::UpdateSettings() {
    camera_.yaw = yaw_->value() * kPi / 180.0;
    camera_.pitch = pitch_->value() * kPi / 180.0;
    camera_.distance = 12.0 / zoom_->value();
    camera_.orthographicScale = 5.2 / zoom_->value();
    camera_.fieldOfView = fov_->value() * kPi / 180.0;
    camera_.perspective = projection_->value() == 0;
    canvas_->redrawView();
}

}
