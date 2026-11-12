#ifndef CLIPPING_PRIMITIVEDIALOG_H
#define CLIPPING_PRIMITIVEDIALOG_H

#include <FL/Fl_Double_Window.H>

#include <string>
#include <vector>

#include "core/Geometry.h"

class Fl_Box;
class Fl_Button;
class Fl_Check_Button;
class Fl_Input;
class Fl_Multiline_Input;
class Fl_Return_Button;

namespace clip {

class PrimitiveDialog : public Fl_Double_Window {
public:
    static bool PromptSegment(Fl_Window* parent, Segment& segment);
    static bool PromptPolygon(Fl_Window* parent, std::vector<Point>& points, bool& hole);

    int handle(int event) override;

private:
    enum Mode {
        MODE_SEGMENT,
        MODE_POLYGON
    };

    PrimitiveDialog(Fl_Window* parent, Mode mode);

    static void OnOk(Fl_Widget* widget, void* data);
    static void OnCancel(Fl_Widget* widget, void* data);

    void Accept();
    bool ParseSegment();
    bool ParsePolygon();
    void SetError(const std::string& text);

    Mode mode_;
    Fl_Input* x1_;
    Fl_Input* y1_;
    Fl_Input* x2_;
    Fl_Input* y2_;
    Fl_Multiline_Input* points_;
    Fl_Check_Button* hole_;
    Fl_Box* error_;
    Segment segment_;
    std::vector<Point> polygonPoints_;
    bool polygonHole_;
    bool accepted_;
};

}

#endif
