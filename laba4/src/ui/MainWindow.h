#ifndef LABA4_MAINWINDOW_H
#define LABA4_MAINWINDOW_H

#include <FL/Fl_Box.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Int_Input.H>
#include <FL/Fl_Output.H>
#include <FL/Fl_Slider.H>

#include "core/VirtualGrid.h"
#include "ui/BenchmarkPanel.h"
#include "ui/GridPainter.h"

class MainWindow : public Fl_Double_Window {
public:
    MainWindow(int width, int height, const char* title);

private:
    static void DrawCallback(Fl_Widget* widget, void* data);
    static void ClearCallback(Fl_Widget* widget, void* data);
    static void ExampleCallback(Fl_Widget* widget, void* data);
    static void ChoiceCallback(Fl_Widget* widget, void* data);
    static void ScaleCallback(Fl_Widget* widget, void* data);
    static void OptionCallback(Fl_Widget* widget, void* data);

    void BuildUi();
    void DrawCurrent();
    void SetExample();
    void UpdateHint();
    bool ReadInt(Fl_Int_Input* input, int& value) const;
    void SetStatus(const char* text);

    Fl_Choice* algorithm_;
    Fl_Int_Input* x1_;
    Fl_Int_Input* y1_;
    Fl_Int_Input* x2_;
    Fl_Int_Input* y2_;
    Fl_Box* hint_;
    Fl_Box* scaleLabel_;
    Fl_Slider* scale_;
    Fl_Check_Button* showGrid_;
    Fl_Check_Button* showAxes_;
    Fl_Check_Button* showLabels_;
    Fl_Output* hover_;
    Fl_Box* status_;
    GridPainter* painter_;
    BenchmarkPanel* benchmarkPanel_;
    VirtualGrid grid_;
};

#endif
