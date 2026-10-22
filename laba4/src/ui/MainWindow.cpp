#include "ui/MainWindow.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <FL/Fl_Button.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Tabs.H>
#include <FL/Fl_Widget.H>

#include "core/RasterEngine.h"

MainWindow::MainWindow(int width, int height, const char* title)
    : Fl_Double_Window(width, height, title),
      algorithm_(0),
      x1_(0),
      y1_(0),
      x2_(0),
      y2_(0),
      hint_(0),
      scaleLabel_(0),
      scale_(0),
      showGrid_(0),
      showAxes_(0),
      showLabels_(0),
      hover_(0),
      status_(0),
      painter_(0),
      benchmarkPanel_(0),
      grid_(61, 45, 30, 22) {
    begin();
    BuildUi();
    end();
    SetExample();
}

void MainWindow::BuildUi() {
    Fl_Tabs* tabs = new Fl_Tabs(10, 10, w() - 20, h() - 20);

    Fl_Group* rasterTab = new Fl_Group(20, 40, w() - 40, h() - 70, "Растр");
    rasterTab->begin();

    Fl_Group* controls = new Fl_Group(30, 55, 260, 720);
    controls->box(FL_DOWN_BOX);
    controls->color(FL_BACKGROUND_COLOR);
    controls->begin();

    Fl_Box* algorithmLabel = new Fl_Box(40, 64, 240, 18, "Алгоритм:");
    algorithmLabel->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    algorithm_ = new Fl_Choice(40, 84, 240, 28);
    algorithm_->add("Пошаговый");
    algorithm_->add("ЦДА");
    algorithm_->add("Брезенхем: линия");
    algorithm_->add("Ву: линия");
    algorithm_->add("Брезенхем: окружность");
    algorithm_->add("Кастл-Питвей: эллипс");
    algorithm_->value(0);
    algorithm_->callback(ChoiceCallback, this);

    Fl_Box* x1Label = new Fl_Box(40, 126, 230, 20, "X1:");
    x1Label->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    x1_ = new Fl_Int_Input(130, 124, 150, 24);

    Fl_Box* y1Label = new Fl_Box(40, 156, 230, 20, "Y1:");
    y1Label->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    y1_ = new Fl_Int_Input(130, 154, 150, 24);

    Fl_Box* x2Label = new Fl_Box(40, 186, 230, 20, "X2 / радиус:");
    x2Label->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    x2_ = new Fl_Int_Input(130, 184, 150, 24);

    Fl_Box* y2Label = new Fl_Box(40, 216, 230, 20, "Y2 / Ry:");
    y2Label->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    y2_ = new Fl_Int_Input(130, 214, 150, 24);

    hint_ = new Fl_Box(40, 248, 240, 72);
    hint_->align(FL_ALIGN_LEFT | FL_ALIGN_TOP | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    hint_->labelsize(11);

    Fl_Button* drawButton = new Fl_Button(40, 330, 240, 34, "Построить");
    drawButton->callback(DrawCallback, this);

    Fl_Button* clearButton = new Fl_Button(40, 372, 240, 32, "Очистить");
    clearButton->callback(ClearCallback, this);

    Fl_Button* exampleButton = new Fl_Button(40, 412, 240, 32, "Пример");
    exampleButton->callback(ExampleCallback, this);

    scaleLabel_ = new Fl_Box(40, 458, 240, 18, "Масштаб: 12 пикс/клетка");
    scaleLabel_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    scale_ = new Fl_Slider(40, 478, 240, 24);
    scale_->type(FL_HOR_NICE_SLIDER);
    scale_->bounds(6, 14);
    scale_->step(1);
    scale_->value(12);
    scale_->callback(ScaleCallback, this);

    showGrid_ = new Fl_Check_Button(40, 514, 230, 22, "Сетка");
    showGrid_->value(1);
    showGrid_->callback(OptionCallback, this);

    showAxes_ = new Fl_Check_Button(40, 538, 230, 22, "Оси координат");
    showAxes_->value(1);
    showAxes_->callback(OptionCallback, this);

    showLabels_ = new Fl_Check_Button(40, 562, 230, 22, "Подписи");
    showLabels_->value(1);
    showLabels_->callback(OptionCallback, this);

    Fl_Box* hoverLabel = new Fl_Box(40, 596, 90, 20, "Клетка:");
    hoverLabel->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    hover_ = new Fl_Output(130, 594, 150, 24);
    hover_->value("-");
    hover_->textsize(12);

    status_ = new Fl_Box(40, 632, 240, 60);
    status_->box(FL_BORDER_BOX);
    status_->color(FL_WHITE);
    status_->align(FL_ALIGN_LEFT | FL_ALIGN_TOP | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    status_->labelsize(11);
    status_->label("Координата — центр клетки.\nОсь Y направлена вверх.");

    controls->end();

    painter_ = new GridPainter(300, 55, w() - 330, h() - 100);
    painter_->SetGrid(&grid_);
    painter_->SetHoverOutput(hover_);
    painter_->SetScale(12);
    painter_->SetShowGrid(true);
    painter_->SetShowAxes(true);
    painter_->SetShowLabels(true);

    rasterTab->end();

    benchmarkPanel_ = new BenchmarkPanel(20, 40, w() - 40, h() - 70);
    benchmarkPanel_->label("Бенчмарк");

    tabs->end();
    UpdateHint();
}

void MainWindow::DrawCallback(Fl_Widget*, void* data) {
    static_cast<MainWindow*>(data)->DrawCurrent();
}

void MainWindow::ClearCallback(Fl_Widget*, void* data) {
    MainWindow* window = static_cast<MainWindow*>(data);
    window->grid_.Clear();
    window->painter_->redraw();
    window->SetStatus("Растровая сетка очищена.");
}

void MainWindow::ExampleCallback(Fl_Widget*, void* data) {
    static_cast<MainWindow*>(data)->SetExample();
}

void MainWindow::ChoiceCallback(Fl_Widget*, void* data) {
    MainWindow* window = static_cast<MainWindow*>(data);
    window->UpdateHint();
    window->SetStatus("Выберите параметры и нажмите «Построить».");
}

void MainWindow::ScaleCallback(Fl_Widget*, void* data) {
    MainWindow* window = static_cast<MainWindow*>(data);
    const int scale = static_cast<int>(window->scale_->value());
    window->painter_->SetScale(scale);
    char text[64];
    std::snprintf(text, sizeof(text), "Масштаб: %d пикс/клетка", scale);
    window->scaleLabel_->copy_label(text);
}

void MainWindow::OptionCallback(Fl_Widget*, void* data) {
    MainWindow* window = static_cast<MainWindow*>(data);
    window->painter_->SetShowGrid(window->showGrid_->value() != 0);
    window->painter_->SetShowAxes(window->showAxes_->value() != 0);
    window->painter_->SetShowLabels(window->showLabels_->value() != 0);
}

bool MainWindow::ReadInt(Fl_Int_Input* input, int& value) const {
    const char* text = input->value();
    if (!text || !*text) {
        return false;
    }
    char* end = 0;
    const long parsed = std::strtol(text, &end, 10);
    if (end == text) {
        return false;
    }
    while (*end == ' ' || *end == '\t') {
        ++end;
    }
    if (*end != '\0') {
        return false;
    }
    value = static_cast<int>(parsed);
    return true;
}

void MainWindow::DrawCurrent() {
    int x1 = 0;
    int y1 = 0;
    int x2 = 0;
    int y2 = 0;
    if (!ReadInt(x1_, x1) || !ReadInt(y1_, y1) ||
        !ReadInt(x2_, x2) || !ReadInt(y2_, y2)) {
        SetStatus("Ошибка: все поля должны содержать целые числа.");
        return;
    }

    grid_.Clear();
    const int algorithm = algorithm_->value();
    switch (algorithm) {
        case 0:
            RasterEngine::StepByStepLine(grid_, x1, y1, x2, y2);
            break;
        case 1:
            RasterEngine::DDALine(grid_, x1, y1, x2, y2);
            break;
        case 2:
            RasterEngine::BresenhamLine(grid_, x1, y1, x2, y2);
            break;
        case 3:
            RasterEngine::WuLine(grid_, x1, y1, x2, y2);
            break;
        case 4:
            RasterEngine::BresenhamCircle(grid_, x1, y1, std::abs(x2));
            break;
        case 5:
            RasterEngine::CastlePitewayEllipse(grid_, x1, y1, std::abs(x2), std::abs(y2));
            break;
        default:
            break;
    }
    painter_->redraw();
    SetStatus("Построение выполнено.");
}

void MainWindow::SetExample() {
    const int algorithm = algorithm_ ? algorithm_->value() : 0;
    if (algorithm == 4 || algorithm == 5) {
        x1_->value("0");
        y1_->value("0");
        x2_->value("14");
        y2_->value("9");
    } else {
        x1_->value("-25");
        y1_->value("-12");
        x2_->value("25");
        y2_->value("12");
    }
    DrawCurrent();
}

void MainWindow::UpdateHint() {
    if (!hint_ || !algorithm_) {
        return;
    }
    const int algorithm = algorithm_->value();
    if (algorithm == 0 || algorithm == 1 || algorithm == 2 || algorithm == 3) {
        hint_->copy_label(
            "Линия: X1,Y1 — начало, X2,Y2 — конец.\n"
            "Алгоритмы работают во всех восьми октантах.");
    } else if (algorithm == 4) {
        hint_->copy_label(
            "Окружность: X1,Y1 — центр, X2 — радиус.\n"
            "Поле Y2 не используется.");
    } else {
        hint_->copy_label(
            "Эллипс: X1,Y1 — центр, X2 — Rx, Y2 — Ry.\n"
            "Алгоритм Кастла-Питвея.");
    }
}

void MainWindow::SetStatus(const char* text) {
    if (status_) {
        status_->copy_label(text);
    }
}
