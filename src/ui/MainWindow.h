#ifndef CLIPPING_MAINWINDOW_H
#define CLIPPING_MAINWINDOW_H

#include <FL/Fl_Window.H>

#include <string>

#include "core/Scene.h"
#include "ui/BenchmarkPanel.h"
#include "ui/CanvasView.h"

class Fl_Box;
class Fl_Check_Button;
class Fl_Choice;
class Fl_Menu_Bar;
class Fl_Tabs;

namespace clip {

class MainWindow : public Fl_Window {
public:
    MainWindow(int width, int height, const char* title = 0);

    void LoadSceneFile(const std::string& path);
    void RefreshAll();
    void SelectTab(int index);

private:
    enum MenuCommand {
        CMD_NONE = 0,
        CMD_OPEN = 1,
        CMD_SAVE = 2,
        CMD_QUIT = 3,
        CMD_EXAMPLE_LINES = 4,
        CMD_EXAMPLE_POLYGON = 5,
        CMD_EXAMPLE_HOLES = 6,
        CMD_EXAMPLE_SELF = 7,
        CMD_EXAMPLE_LARGE = 8,
        CMD_ADD_SEGMENT = 9,
        CMD_ADD_POLYGON = 10,
        CMD_REMOVE_LAST_SEGMENT = 11,
        CMD_REMOVE_LAST_POLYGON = 12,
        CMD_CLEAR_SCENE = 13,
        CMD_FINISH_POLYGON = 14,
        CMD_CANCEL_DRAW = 15
    };

    static void OnMenu(Fl_Widget* widget, void* data);
    static void OnFit(Fl_Widget* widget, void* data);
    static void OnAlgorithm(Fl_Widget* widget, void* data);
    static void OnToggle(Fl_Widget* widget, void* data);
    static void OnTool(Fl_Widget* widget, void* data);
    static void OnCanvasChanged(void* data);

    void OpenFile();
    void SaveFile();
    void LoadExample(MenuCommand command);
    void AddSegmentDialog();
    void AddPolygonDialog();
    void RemoveLastSegment();
    void RemoveLastPolygon();
    void ClearScene();
    void RefreshScene(bool refit);
    void SetDrawTool(int index);
    void UpdateStatus();

    Scene scene_;
    Fl_Menu_Bar* menu_;
    Fl_Choice* algorithmChoice_;
    Fl_Choice* toolChoice_;
    Fl_Check_Button* originalCheck_;
    Fl_Check_Button* clippedCheck_;
    Fl_Check_Button* windowCheck_;
    Fl_Tabs* tabs_;
    CanvasView* lineCanvas_;
    CanvasView* polygonCanvas_;
    BenchmarkPanel* benchmarkPanel_;
    Fl_Box* status_;
};

}

#endif
