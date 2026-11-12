#include "ui/BenchmarkPanel.h"

#include <FL/Fl_Button.H>
#include <FL/Fl_Text_Buffer.H>
#include <FL/Fl_Text_Display.H>

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "core/Benchmark.h"
#include "core/ClipAlgorithms.h"
#include "core/Geometry.h"

namespace clip {

namespace {

std::vector<Rect> BuildQueries(const Rect& window, int count) {
    std::vector<Rect> queries;
    const double centerX = (window.xmin + window.xmax) * 0.5;
    const double centerY = (window.ymin + window.ymax) * 0.5;
    const double baseWidth = std::max(1.0, window.Width());
    const double baseHeight = std::max(1.0, window.Height());
    for (int i = 0; i < count; ++i) {
        const double factor = 0.35 + static_cast<double>(i % 7) * 0.11;
        const double width = baseWidth * factor;
        const double height = baseHeight * factor;
        const double offsetX = static_cast<double>((i * 37) % 100 - 50) * width / 260.0;
        const double offsetY = static_cast<double>((i * 53) % 100 - 50) * height / 260.0;
        queries.push_back(Rect(centerX + offsetX - width * 0.5,
                               centerY + offsetY - height * 0.5,
                               centerX + offsetX + width * 0.5,
                               centerY + offsetY + height * 0.5));
    }
    return queries;
}

std::string FormatDouble(double value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(3) << value;
    return stream.str();
}

}

BenchmarkPanel::BenchmarkPanel(int x, int y, int width, int height, Scene* scene)
    : Fl_Group(x, y, width, height), scene_(scene), buffer_(0), output_(0) {
    box(FL_FLAT_BOX);
    begin();

    const int buttonY = y + 10;
    Fl_Button* lineButton = new Fl_Button(x + 12, buttonY, 160, 30, "3 алгоритма");
    lineButton->callback(OnLineComparison, this);

    Fl_Button* depthButton = new Fl_Button(x + 184, buttonY, 180, 30, "Глубина дерева");
    depthButton->callback(OnDepthBenchmark, this);

    Fl_Button* largeButton = new Fl_Button(x + 376, buttonY, 180, 30, "500 000 отрезков");
    largeButton->callback(OnLargeBenchmark, this);

    Fl_Button* clearButton = new Fl_Button(x + 568, buttonY, 100, 30, "Очистить");
    clearButton->callback(OnClear, this);

    buffer_ = new Fl_Text_Buffer();
    output_ = new Fl_Text_Display(x + 12, buttonY + 42, width - 24, height - 62);
    output_->buffer(buffer_);
    output_->textfont(FL_COURIER);
    output_->textsize(12);
    output_->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);
    output_->box(FL_DOWN_BOX);

    end();
    resizable(output_);
    ClearOutput();
}

void BenchmarkPanel::SetScene(Scene* scene) {
    scene_ = scene;
}

void BenchmarkPanel::ClearOutput() {
    buffer_->text("");
}

void BenchmarkPanel::ShowText(const std::string& text) {
    buffer_->text(text.c_str());
    output_->insert_position(0);
    output_->show_insert_position();
}

void BenchmarkPanel::OnLineComparison(Fl_Widget*, void* data) {
    static_cast<BenchmarkPanel*>(data)->RunLineComparison();
}

void BenchmarkPanel::OnDepthBenchmark(Fl_Widget*, void* data) {
    static_cast<BenchmarkPanel*>(data)->RunDepthBenchmark();
}

void BenchmarkPanel::OnLargeBenchmark(Fl_Widget*, void* data) {
    static_cast<BenchmarkPanel*>(data)->RunLargeBenchmark();
}

void BenchmarkPanel::OnClear(Fl_Widget*, void* data) {
    static_cast<BenchmarkPanel*>(data)->ClearOutput();
}

void BenchmarkPanel::RunLineComparison() {
    std::vector<Segment> segments;
    Rect window(-55.0, -40.0, 55.0, 40.0);
    if (scene_ && !scene_->segments.empty()) {
        segments = scene_->segments;
        window = scene_->window;
    } else {
        segments = GenerateRandomSegments(20000, Bounds(-150.0, -100.0, 150.0, 100.0), 1001u);
    }

    const std::vector<LineBenchmarkRow> rows =
        Benchmark::RunLineBenchmark(segments, window);

    std::ostringstream stream;
    stream << "Отрезков: " << segments.size() << "\n\n";
    stream << std::left << std::setw(22) << "Алгоритм"
           << std::right << std::setw(14) << "Умножения"
           << std::setw(12) << "Деления"
           << std::setw(12) << "Видимых"
           << std::setw(12) << "Время, мс" << "\n";
    stream << std::string(72, '-') << "\n";
    for (std::size_t i = 0; i < rows.size(); ++i) {
        stream << std::left << std::setw(22)
               << LineClipper::AlgorithmName(rows[i].algorithm)
               << std::right << std::setw(14) << rows[i].multiplications
               << std::setw(12) << rows[i].divisions
               << std::setw(12) << rows[i].visibleCount
               << std::setw(12) << FormatDouble(rows[i].milliseconds) << "\n";
    }
    stream << "\nПодсчёт операций относится ко всем отрезкам сцены.\n";
    ShowText(stream.str());
}

void BenchmarkPanel::RunDepthBenchmark() {
    const Bounds bounds(-150.0, -100.0, 150.0, 100.0);
    const std::vector<Segment> segments =
        GenerateRandomShortSegments(100000, bounds, 9.0, 2002u);
    const std::vector<Rect> queries =
        BuildQueries(Rect(-55.0, -40.0, 55.0, 40.0), 100);

    std::vector<int> depths;
    depths.push_back(4);
    depths.push_back(6);
    depths.push_back(8);
    depths.push_back(10);
    depths.push_back(12);
    const std::vector<TreeBenchmarkRow> rows =
        Benchmark::RunTreeBenchmark(segments, bounds, queries, depths, 16, 3);

    std::ostringstream stream;
    stream << "Квадродерево: 100 000 отрезков, 100 запросов\n\n";
    stream << std::left << std::setw(8) << "Глубина"
           << std::right << std::setw(12) << "Узлов"
           << std::setw(14) << "Построение"
           << std::setw(14) << "Прямой, мс"
           << std::setw(16) << "Индекс, мс"
           << std::setw(12) << "Ускорение" << "\n";
    stream << std::string(76, '-') << "\n";
    for (std::size_t i = 0; i < rows.size(); ++i) {
        stream << std::left << std::setw(8) << rows[i].depth
               << std::right << std::setw(12) << rows[i].nodeCount
               << std::setw(14) << FormatDouble(rows[i].buildMilliseconds)
               << std::setw(14) << FormatDouble(rows[i].directMilliseconds)
               << std::setw(16) << FormatDouble(rows[i].indexedMilliseconds)
               << std::setw(12) << FormatDouble(rows[i].speedup) << "\n";
    }
    stream << "\nПрямой поиск: AABB-фильтр по всем отрезкам.\n";
    stream << "Индекс: обход квадродерева и AABB-фильтр в листьях.\n";
    ShowText(stream.str());
}

void BenchmarkPanel::RunLargeBenchmark() {
    const Bounds bounds(-150.0, -100.0, 150.0, 100.0);
    const std::vector<Segment> segments =
        GenerateRandomShortSegments(500000, bounds, 9.0, 4004u);
    const std::vector<Rect> queries =
        BuildQueries(Rect(-55.0, -40.0, 55.0, 40.0), 100);

    std::vector<int> depths;
    depths.push_back(10);
    depths.push_back(12);
    const std::vector<TreeBenchmarkRow> rows =
        Benchmark::RunTreeBenchmark(segments, bounds, queries, depths, 32, 1);

    std::ostringstream stream;
    stream << "500 000 отрезков, 100 запросов\n\n";
    stream << std::left << std::setw(8) << "Глубина"
           << std::right << std::setw(12) << "Узлов"
           << std::setw(14) << "Построение"
           << std::setw(14) << "Прямой, мс"
           << std::setw(16) << "Индекс, мс"
           << std::setw(16) << "Запрос, мс"
           << std::setw(12) << "Ускорение" << "\n";
    stream << std::string(92, '-') << "\n";
    for (std::size_t i = 0; i < rows.size(); ++i) {
        stream << std::left << std::setw(8) << rows[i].depth
               << std::right << std::setw(12) << rows[i].nodeCount
               << std::setw(14) << FormatDouble(rows[i].buildMilliseconds)
               << std::setw(14) << FormatDouble(rows[i].directMilliseconds)
               << std::setw(16) << FormatDouble(rows[i].indexedMilliseconds)
               << std::setw(16) << FormatDouble(rows[i].averageIndexedMilliseconds)
               << std::setw(12) << FormatDouble(rows[i].speedup) << "\n";
    }
    stream << "\nОценка для 60 FPS: бюджет 16.7 мс на кадр.\n";
    ShowText(stream.str());
}

}
