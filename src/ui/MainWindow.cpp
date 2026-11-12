#include "ui/MainWindow.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_File_Chooser.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Tabs.H>
#include <FL/fl_ask.H>

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "core/SceneIO.h"
#include "ui/PrimitiveDialog.h"

namespace clip {

namespace {

const char* AlgorithmLabel(LineClipAlgorithm algorithm) {
    return LineClipper::AlgorithmName(algorithm);
}

}

MainWindow::MainWindow(int width, int height, const char* title)
    : Fl_Window(width, height, title ? title : "Лабораторная 5, вариант 21: отсечение"),
      scene_(), menu_(0), algorithmChoice_(0), toolChoice_(0), originalCheck_(0),
      clippedCheck_(0), windowCheck_(0), tabs_(0), lineCanvas_(0),
      polygonCanvas_(0), benchmarkPanel_(0), status_(0) {
    scene_.AddExampleLines();
    size_range(900, 600);

    menu_ = new Fl_Menu_Bar(0, 0, width, 26);
    menu_->add("Файл/Открыть...", FL_CTRL + 'o', OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_OPEN)));
    menu_->add("Файл/Сохранить...", FL_CTRL + 's', OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_SAVE)));
    menu_->add("Файл/Выход", FL_CTRL + 'q', OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_QUIT)));
    menu_->add("Сцена/Добавить отрезок...", 0, OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_ADD_SEGMENT)));
    menu_->add("Сцена/Добавить многоугольник...", 0, OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_ADD_POLYGON)));
    menu_->add("Сцена/Удалить последний отрезок", 0, OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_REMOVE_LAST_SEGMENT)));
    menu_->add("Сцена/Удалить последний многоугольник", 0, OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_REMOVE_LAST_POLYGON)));
    menu_->add("Сцена/Очистить сцену...", 0, OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_CLEAR_SCENE)));
    menu_->add("Сцена/Завершить многоугольник", 0, OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_FINISH_POLYGON)));
    menu_->add("Сцена/Отменить рисование", 0, OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_CANCEL_DRAW)));
    menu_->add("Примеры/Отрезки", 0, OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_EXAMPLE_LINES)));
    menu_->add("Примеры/Выпуклые многоугольники", 0, OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_EXAMPLE_POLYGON)));
    menu_->add("Примеры/Многоугольник с дырами", 0, OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_EXAMPLE_HOLES)));
    menu_->add("Примеры/Самопересечение", 0, OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_EXAMPLE_SELF)));
    menu_->add("Примеры/500 000 отрезков", 0, OnMenu,
               reinterpret_cast<void*>(static_cast<std::intptr_t>(CMD_EXAMPLE_LARGE)));

    Fl_Button* fitButton = new Fl_Button(10, 34, 86, 30, "Вписать");
    fitButton->callback(OnFit, this);

    algorithmChoice_ = new Fl_Choice(172, 34, 232, 30, "Алгоритм:");
    algorithmChoice_->add("Средняя точка");
    algorithmChoice_->add("Сазерленд-Коэн");
    algorithmChoice_->add("Лианг-Барски");
    algorithmChoice_->value(0);
    algorithmChoice_->callback(OnAlgorithm, this);

    originalCheck_ = new Fl_Check_Button(432, 34, 110, 30, "Исходные");
    originalCheck_->value(1);
    originalCheck_->callback(OnToggle, this);

    clippedCheck_ = new Fl_Check_Button(548, 34, 110, 30, "Результат");
    clippedCheck_->value(1);
    clippedCheck_->callback(OnToggle, this);

    windowCheck_ = new Fl_Check_Button(664, 34, 90, 30, "Окно");
    windowCheck_->value(1);
    windowCheck_->callback(OnToggle, this);

    toolChoice_ = new Fl_Choice(760, 34, 130, 30);
    toolChoice_->add("Просмотр");
    toolChoice_->add("Отрезок");
    toolChoice_->add("Многоугольник");
    toolChoice_->value(0);
    toolChoice_->callback(OnTool, this);
    toolChoice_->tooltip("Режим рисования");

    tabs_ = new Fl_Tabs(0, 72, width, height - 72 - 28);
    const int pageY = tabs_->y() + 25;
    const int pageHeight = tabs_->h() - 25;

    Fl_Group* linesPage = new Fl_Group(0, pageY, width, pageHeight, "Отрезки");
    linesPage->begin();
    lineCanvas_ = new CanvasView(0, pageY, width, pageHeight);
    linesPage->end();

    Fl_Group* polygonsPage = new Fl_Group(0, pageY, width, pageHeight, "Многоугольники");
    polygonsPage->begin();
    polygonCanvas_ = new CanvasView(0, pageY, width, pageHeight);
    polygonCanvas_->SetMode(CANVAS_POLYGONS);
    polygonsPage->end();

    Fl_Group* benchmarkPage = new Fl_Group(0, pageY, width, pageHeight, "Бенчмарк");
    benchmarkPage->begin();
    benchmarkPanel_ = new BenchmarkPanel(0, pageY, width, pageHeight, &scene_);
    benchmarkPage->end();
    tabs_->end();

    status_ = new Fl_Box(0, height - 28, width, 28);
    status_->box(FL_DOWN_BOX);
    status_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    resizable(tabs_);
    end();

    lineCanvas_->SetChangeCallback(OnCanvasChanged, this);
    polygonCanvas_->SetChangeCallback(OnCanvasChanged, this);
    RefreshAll();
}

void MainWindow::LoadSceneFile(const std::string& path) {
    Scene loaded;
    std::string error;
    if (!SceneIO::Load(path, loaded, error)) {
        fl_alert("%s", error.c_str());
        return;
    }
    scene_ = loaded;
    SetDrawTool(0);
    RefreshAll();
}

void MainWindow::SelectTab(int index) {
    if (!tabs_ || index < 0 || index >= tabs_->children()) {
        return;
    }
    tabs_->value(tabs_->child(index));
    tabs_->redraw();
}

void MainWindow::RefreshAll() {
    lineCanvas_->SetScene(&scene_);
    polygonCanvas_->SetScene(&scene_);
    benchmarkPanel_->SetScene(&scene_);
    UpdateStatus();
    lineCanvas_->redraw();
    polygonCanvas_->redraw();
}

void MainWindow::RefreshScene(bool refit) {
    lineCanvas_->RefreshGeometry(refit);
    polygonCanvas_->RefreshGeometry(refit);
    benchmarkPanel_->SetScene(&scene_);
    UpdateStatus();
    lineCanvas_->redraw();
    polygonCanvas_->redraw();
}

void MainWindow::SetDrawTool(int index) {
    if (index < 0 || index > 2) {
        index = 0;
    }
    toolChoice_->value(index);
    lineCanvas_->SetDrawTool(CANVAS_DRAW_NONE);
    polygonCanvas_->SetDrawTool(CANVAS_DRAW_NONE);
    if (index == 1) {
        lineCanvas_->SetDrawTool(CANVAS_DRAW_SEGMENT);
        SelectTab(0);
    } else if (index == 2) {
        polygonCanvas_->SetDrawTool(CANVAS_DRAW_POLYGON);
        SelectTab(1);
    }
    UpdateStatus();
}

void MainWindow::AddSegmentDialog() {
    Segment segment;
    if (!PrimitiveDialog::PromptSegment(this, segment)) {
        return;
    }
    if (!scene_.AddSegment(segment)) {
        fl_alert("Не удалось добавить отрезок.");
        return;
    }
    SetDrawTool(0);
    SelectTab(0);
    RefreshScene(true);
}

void MainWindow::AddPolygonDialog() {
    std::vector<Point> points;
    bool hole = false;
    if (!PrimitiveDialog::PromptPolygon(this, points, hole)) {
        return;
    }
    if (!scene_.AddPolygon(points, hole)) {
        fl_alert("Не удалось добавить многоугольник.");
        return;
    }
    SetDrawTool(0);
    SelectTab(1);
    RefreshScene(true);
}

void MainWindow::RemoveLastSegment() {
    if (!scene_.RemoveLastSegment()) {
        fl_alert("В сцене нет отрезков.");
        return;
    }
    SetDrawTool(0);
    SelectTab(0);
    RefreshScene(false);
}

void MainWindow::RemoveLastPolygon() {
    if (!scene_.RemoveLastPolygon()) {
        fl_alert("В сцене нет многоугольников.");
        return;
    }
    SetDrawTool(0);
    SelectTab(1);
    RefreshScene(false);
}

void MainWindow::ClearScene() {
    if (scene_.segments.empty() && scene_.polygons.empty()) {
        return;
    }
    if (fl_choice("Очистить все отрезки и многоугольники?",
                  "Отмена", "Очистить", 0) != 1) {
        return;
    }
    scene_.Clear();
    SetDrawTool(0);
    RefreshScene(true);
}

void MainWindow::OpenFile() {
    Fl_File_Chooser chooser(".", "*.txt\t*.dat\t*.scene\t*", Fl_File_Chooser::SINGLE,
                            "Открыть сцену");
    chooser.show();
    while (chooser.shown()) {
        Fl::wait();
    }
    if (chooser.count() > 0 && chooser.value()) {
        LoadSceneFile(chooser.value());
    }
}

void MainWindow::SaveFile() {
    Fl_File_Chooser chooser(".", "*.txt\t*.dat\t*.scene", Fl_File_Chooser::CREATE,
                            "Сохранить сцену");
    chooser.show();
    while (chooser.shown()) {
        Fl::wait();
    }
    if (chooser.count() == 0 || !chooser.value()) {
        return;
    }

    std::string error;
    if (!SceneIO::Save(chooser.value(), scene_, error)) {
        fl_alert("%s", error.c_str());
        return;
    }
    scene_.sourcePath = chooser.value();
    UpdateStatus();
}

void MainWindow::LoadExample(MenuCommand command) {
    if (command == CMD_EXAMPLE_LINES) {
        scene_.AddExampleLines();
    } else if (command == CMD_EXAMPLE_POLYGON) {
        scene_.AddExamplePolygon();
    } else if (command == CMD_EXAMPLE_HOLES) {
        scene_.AddExampleHoles();
    } else if (command == CMD_EXAMPLE_SELF) {
        scene_.AddExampleSelfIntersection();
    } else if (command == CMD_EXAMPLE_LARGE) {
        scene_.AddRandomShortLines(500000, 1701u);
    }
    SetDrawTool(0);
    RefreshAll();
}

void MainWindow::UpdateStatus() {
    const Rect window = NormalizedRect(scene_.window);
    const int tool = toolChoice_ ? toolChoice_->value() : 0;
    const char* toolName = tool == 1 ? "отрезок"
                          : tool == 2 ? "многоугольник"
                                      : "просмотр";
    char buffer[512];
    std::snprintf(buffer, sizeof(buffer),
                  "Окно: [%.2f, %.2f] - [%.2f, %.2f]   Алгоритм: %s   "
                  "Режим: %s   Shift+ЛКМ / ПКМ или два пальца — сдвиг, "
                  "край/угол окна — размер, ползунок — масштаб",
                  window.xmin, window.ymin, window.xmax, window.ymax,
                  AlgorithmLabel(lineCanvas_->Algorithm()), toolName);
    status_->copy_label(buffer);
}

void MainWindow::OnMenu(Fl_Widget* widget, void* data) {
    MainWindow* self = static_cast<MainWindow*>(widget->window());
    const std::intptr_t command = reinterpret_cast<std::intptr_t>(data);
    if (command == CMD_OPEN) {
        self->OpenFile();
    } else if (command == CMD_SAVE) {
        self->SaveFile();
    } else if (command == CMD_QUIT) {
        self->hide();
    } else if (command == CMD_ADD_SEGMENT) {
        self->AddSegmentDialog();
    } else if (command == CMD_ADD_POLYGON) {
        self->AddPolygonDialog();
    } else if (command == CMD_REMOVE_LAST_SEGMENT) {
        self->RemoveLastSegment();
    } else if (command == CMD_REMOVE_LAST_POLYGON) {
        self->RemoveLastPolygon();
    } else if (command == CMD_CLEAR_SCENE) {
        self->ClearScene();
    } else if (command == CMD_FINISH_POLYGON) {
        self->polygonCanvas_->FinishDrawing();
    } else if (command == CMD_CANCEL_DRAW) {
        self->SetDrawTool(0);
    } else {
        self->LoadExample(static_cast<MenuCommand>(command));
    }
}

void MainWindow::OnTool(Fl_Widget*, void* data) {
    MainWindow* self = static_cast<MainWindow*>(data);
    self->SetDrawTool(self->toolChoice_->value());
}

void MainWindow::OnFit(Fl_Widget* widget, void*) {
    MainWindow* self = static_cast<MainWindow*>(widget->window());
    self->lineCanvas_->FitScene();
    self->polygonCanvas_->FitScene();
    self->lineCanvas_->redraw();
    self->polygonCanvas_->redraw();
    self->UpdateStatus();
}

void MainWindow::OnAlgorithm(Fl_Widget* widget, void*) {
    MainWindow* self = static_cast<MainWindow*>(widget->window());
    const int value = self->algorithmChoice_->value();
    LineClipAlgorithm algorithm = LINE_MIDPOINT;
    if (value == 1) {
        algorithm = LINE_SUTHERLAND_COHEN;
    } else if (value == 2) {
        algorithm = LINE_LIANG_BARSKY;
    }
    self->lineCanvas_->SetAlgorithm(algorithm);
    self->UpdateStatus();
}

void MainWindow::OnToggle(Fl_Widget* widget, void*) {
    MainWindow* self = static_cast<MainWindow*>(widget->window());
    const bool original = self->originalCheck_->value() != 0;
    const bool clipped = self->clippedCheck_->value() != 0;
    const bool window = self->windowCheck_->value() != 0;
    self->lineCanvas_->SetShowOriginal(original);
    self->polygonCanvas_->SetShowOriginal(original);
    self->lineCanvas_->SetShowClipped(clipped);
    self->polygonCanvas_->SetShowClipped(clipped);
    self->lineCanvas_->SetShowWindow(window);
    self->polygonCanvas_->SetShowWindow(window);
}

void MainWindow::OnCanvasChanged(void* data) {
    MainWindow* self = static_cast<MainWindow*>(data);
    self->lineCanvas_->redraw();
    self->polygonCanvas_->redraw();
    self->UpdateStatus();
}

}
