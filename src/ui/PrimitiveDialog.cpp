#include "ui/PrimitiveDialog.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Multiline_Input.H>
#include <FL/Fl_Return_Button.H>

#include <cmath>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

namespace clip {

namespace {

std::string Trim(const std::string& text) {
    std::size_t begin = 0;
    while (begin < text.size() &&
           (text[begin] == ' ' || text[begin] == '\t' ||
            text[begin] == '\r' || text[begin] == '\n')) {
        ++begin;
    }
    std::size_t end = text.size();
    while (end > begin &&
           (text[end - 1] == ' ' || text[end - 1] == '\t' ||
            text[end - 1] == '\r' || text[end - 1] == '\n')) {
        --end;
    }
    return text.substr(begin, end - begin);
}

bool ParseNumberToken(const std::string& token, double& value) {
    const std::string trimmed = Trim(token);
    if (trimmed.empty()) {
        return false;
    }
    std::string normalized = trimmed;
    for (std::size_t i = 0; i < normalized.size(); ++i) {
        if (normalized[i] == ',') {
            normalized[i] = '.';
        }
    }
    char* end = 0;
    const double parsed = std::strtod(normalized.c_str(), &end);
    if (end == normalized.c_str() || *end != '\0' || !std::isfinite(parsed)) {
        return false;
    }
    value = parsed;
    return true;
}

bool ParsePointLine(const std::string& line, Point& point) {
    std::string normalized = line;
    for (std::size_t i = 0; i < normalized.size(); ++i) {
        if (normalized[i] == ';' || normalized[i] == '\t') {
            normalized[i] = ' ';
        }
    }
    std::istringstream stream(normalized);
    std::string first;
    std::string second;
    std::string extra;
    if (!(stream >> first >> second) || (stream >> extra)) {
        return false;
    }
    return ParseNumberToken(first, point.x) && ParseNumberToken(second, point.y);
}

}

bool PrimitiveDialog::PromptSegment(Fl_Window* parent, Segment& segment) {
    PrimitiveDialog dialog(parent, MODE_SEGMENT);
    dialog.show();
    while (dialog.shown()) {
        Fl::wait();
    }
    if (!dialog.accepted_) {
        return false;
    }
    segment = dialog.segment_;
    return true;
}

bool PrimitiveDialog::PromptPolygon(Fl_Window* parent, std::vector<Point>& points,
                                    bool& hole) {
    PrimitiveDialog dialog(parent, MODE_POLYGON);
    dialog.show();
    while (dialog.shown()) {
        Fl::wait();
    }
    if (!dialog.accepted_) {
        return false;
    }
    points = dialog.polygonPoints_;
    hole = dialog.polygonHole_;
    return true;
}

PrimitiveDialog::PrimitiveDialog(Fl_Window* parent, Mode mode)
    : Fl_Double_Window(520, mode == MODE_SEGMENT ? 300 : 420),
      mode_(mode), x1_(0), y1_(0), x2_(0), y2_(0), points_(0), hole_(0),
      error_(0), segment_(), polygonPoints_(), polygonHole_(false),
      accepted_(false) {
    begin();
    if (mode_ == MODE_SEGMENT) {
        copy_label("Добавить отрезок");
        x1_ = new Fl_Input(110, 20, 390, 28, "X1:");
        y1_ = new Fl_Input(110, 56, 390, 28, "Y1:");
        x2_ = new Fl_Input(110, 92, 390, 28, "X2:");
        y2_ = new Fl_Input(110, 128, 390, 28, "Y2:");
        x1_->value("-10");
        y1_->value("-10");
        x2_->value("10");
        y2_->value("10");
        error_ = new Fl_Box(20, 176, 480, 40);
    } else {
        copy_label("Добавить многоугольник");
        Fl_Box* hint = new Fl_Box(20, 12, 480, 20,
                                  "Вершины: одна точка x y на строку");
        hint->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        points_ = new Fl_Multiline_Input(20, 36, 480, 240);
        points_->value("-20 -20\n20 -20\n0 20");
        hole_ = new Fl_Check_Button(20, 284, 120, 28, "Дыра");
        error_ = new Fl_Box(20, 320, 480, 34);
    }

    error_->box(FL_FLAT_BOX);
    error_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    error_->labelcolor(FL_RED);
    error_->labelsize(12);

    Fl_Return_Button* ok = new Fl_Return_Button(290, mode_ == MODE_SEGMENT ? 236 : 370,
                                                100, 34, "Добавить");
    Fl_Button* cancel = new Fl_Button(400, mode_ == MODE_SEGMENT ? 236 : 370,
                                      100, 34, "Отмена");
    ok->callback(OnOk, this);
    cancel->callback(OnCancel, this);
    end();

    set_modal();
    if (parent) {
        position(parent->x() + (parent->w() - w()) / 2,
                 parent->y() + (parent->h() - h()) / 2);
    }
    if (x1_) {
        Fl::focus(x1_);
    } else if (points_) {
        Fl::focus(points_);
    }
}

int PrimitiveDialog::handle(int event) {
    if (event == FL_KEYDOWN && Fl::event_key() == FL_Escape) {
        hide();
        return 1;
    }
    return Fl_Double_Window::handle(event);
}

void PrimitiveDialog::OnOk(Fl_Widget*, void* data) {
    static_cast<PrimitiveDialog*>(data)->Accept();
}

void PrimitiveDialog::OnCancel(Fl_Widget*, void* data) {
    static_cast<PrimitiveDialog*>(data)->hide();
}

void PrimitiveDialog::Accept() {
    error_->copy_label("");
    const bool ok = mode_ == MODE_SEGMENT ? ParseSegment() : ParsePolygon();
    if (!ok) {
        return;
    }
    accepted_ = true;
    hide();
}

bool PrimitiveDialog::ParseSegment() {
    Point a;
    Point b;
    if (!ParseNumberToken(x1_->value(), a.x) ||
        !ParseNumberToken(y1_->value(), a.y) ||
        !ParseNumberToken(x2_->value(), b.x) ||
        !ParseNumberToken(y2_->value(), b.y)) {
        SetError("Все четыре координаты должны быть числами.");
        return false;
    }
    segment_ = Segment(a, b);
    return true;
}

bool PrimitiveDialog::ParsePolygon() {
    polygonPoints_.clear();
    std::istringstream stream(points_->value());
    std::string line;
    int lineNumber = 0;
    while (std::getline(stream, line)) {
        ++lineNumber;
        const std::string trimmed = Trim(line);
        if (trimmed.empty() || trimmed[0] == '#') {
            continue;
        }
        Point point;
        if (!ParsePointLine(trimmed, point)) {
            std::ostringstream message;
            message << "Строка " << lineNumber << ": ожидалось два числа x y.";
            SetError(message.str());
            polygonPoints_.clear();
            return false;
        }
        polygonPoints_.push_back(point);
    }
    if (polygonPoints_.size() < 3) {
        SetError("Для многоугольника нужно не меньше трёх точек.");
        polygonPoints_.clear();
        return false;
    }
    polygonHole_ = hole_ && hole_->value() != 0;
    return true;
}

void PrimitiveDialog::SetError(const std::string& text) {
    error_->copy_label(text.c_str());
    error_->redraw();
}

}
