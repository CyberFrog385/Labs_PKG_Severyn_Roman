#ifndef LABA6_MAINWINDOW_H
#define LABA6_MAINWINDOW_H

#include <cstdint>

#include <FL/Fl_Double_Window.H>

#include "core/Camera.h"
#include "core/Scene3D.h"
#include "core/texture.h"

class Fl_Button;
class Fl_Choice;
class Fl_Value_Slider;

namespace lab {

class InfoPanel;
class ViewCanvas;

class MainWindow : public Fl_Double_Window {
public:
    MainWindow();
    explicit MainWindow(std::uint32_t seed);

private:
    static void RegenerateCallback(Fl_Widget* widget, void* data);
    static void SettingsCallback(Fl_Widget* widget, void* data);
    static void VariantCallback(Fl_Widget* widget, void* data);
    static void CanvasCallback(Fl_Widget* widget, void* data);
    void Regenerate();
    void UpdateSettings();
    void UpdateVariant();
    void UpdateRotationSliders();

    Scene3D scene_;
    Camera camera_;
    std::uint32_t seed_;
    Texture texture_;
    Fl_Button* regenerate_;
    ViewCanvas* canvas_;
    InfoPanel* info_;
    Fl_Choice* variant_;
    Fl_Choice* projection_;
    Fl_Value_Slider* yaw_;
    Fl_Value_Slider* pitch_;
    Fl_Value_Slider* zoom_;
    Fl_Value_Slider* fov_;
};

}

#endif
