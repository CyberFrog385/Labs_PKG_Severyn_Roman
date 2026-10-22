#include "ui/BenchmarkPanel.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/fl_draw.H>

namespace {

void DrawCenteredText(const std::string& text, int cx, int baselineY) {
    int width = 0;
    int height = 0;
    fl_measure(text.c_str(), width, height, 0);
    fl_draw(text.c_str(), cx - width / 2, baselineY);
}

void DrawRightText(const std::string& text, int rightX, int baselineY) {
    int width = 0;
    int height = 0;
    fl_measure(text.c_str(), width, height, 0);
    fl_draw(text.c_str(), rightX - width, baselineY);
}

std::string FormatNumber(double value, int decimals) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
    return std::string(buffer);
}

}

BenchmarkChart::BenchmarkChart(int x, int y, int w, int h, const char* title)
    : Fl_Widget(x, y, w, h, 0),
      title_(title ? title : ""),
      xLabel_(),
      yLabel_() {
    box(FL_DOWN_BOX);
    color(FL_WHITE);
}

void BenchmarkChart::SetData(const std::vector<ChartSeries>& series,
                             const std::string& xLabel,
                             const std::string& yLabel) {
    series_ = series;
    xLabel_ = xLabel;
    yLabel_ = yLabel;
    redraw();
}

void BenchmarkChart::draw() {
    fl_color(FL_WHITE);
    fl_rectf(x(), y(), w(), h());
    fl_color(FL_BLACK);
    fl_rect(x(), y(), w(), h());

    fl_font(FL_HELVETICA_BOLD, 12);
    fl_color(FL_BLACK);
    fl_draw(title_.c_str(), x() + 10, y() + 18);

    if (series_.empty()) {
        fl_font(FL_HELVETICA, 12);
        DrawCenteredText("Нет данных", x() + w() / 2, y() + h() / 2);
        return;
    }

    const int left = x() + 58;
    const int top = y() + 30;
    const int right = x() + w() - 16;
    const int bottom = y() + h() - 58;

    double maxX = 1.0;
    double maxY = 1.0;
    for (std::size_t s = 0; s < series_.size(); ++s) {
        for (std::size_t i = 0; i < series_[s].x.size(); ++i) {
            maxX = std::max(maxX, series_[s].x[i]);
            maxY = std::max(maxY, series_[s].y[i]);
        }
    }
    maxY *= 1.08;

    fl_font(FL_HELVETICA, 10);
    fl_color(FL_BLACK);
    fl_line(left, bottom, right, bottom);
    fl_line(left, top, left, bottom);

    for (int i = 0; i <= 5; ++i) {
        const double ratio = static_cast<double>(i) / 5.0;
        const int px = left + static_cast<int>((right - left) * ratio);
        fl_line(px, bottom, px, bottom + 4);
        const int decimals = maxX >= 20.0 ? 0 : 1;
        DrawCenteredText(FormatNumber(maxX * ratio, decimals), px, bottom + 16);

        const int py = bottom - static_cast<int>((bottom - top) * ratio);
        fl_line(left - 4, py, left, py);
        DrawRightText(FormatNumber(maxY * ratio, 2), left - 6, py + 4);
    }

    for (std::size_t s = 0; s < series_.size(); ++s) {
        fl_color(series_[s].color);
        for (std::size_t i = 0; i + 1 < series_[s].x.size(); ++i) {
            const int x1 = left + static_cast<int>((right - left) *
                (series_[s].x[i] / maxX));
            const int y1 = bottom - static_cast<int>((bottom - top) *
                (series_[s].y[i] / maxY));
            const int x2 = left + static_cast<int>((right - left) *
                (series_[s].x[i + 1] / maxX));
            const int y2 = bottom - static_cast<int>((bottom - top) *
                (series_[s].y[i + 1] / maxY));
            fl_line(x1, y1, x2, y2);
        }
        for (std::size_t i = 0; i < series_[s].x.size(); ++i) {
            const int px = left + static_cast<int>((right - left) *
                (series_[s].x[i] / maxX));
            const int py = bottom - static_cast<int>((bottom - top) *
                (series_[s].y[i] / maxY));
            fl_rectf(px - 2, py - 2, 4, 4);
        }
    }

    fl_font(FL_HELVETICA, 10);
    fl_color(FL_BLACK);
    DrawCenteredText(xLabel_, (left + right) / 2, bottom + 34);

    const int legendY = y() + h() - 10;
    const int legendWidth = std::max(1, (w() - 30) / static_cast<int>(series_.size()));
    for (std::size_t s = 0; s < series_.size(); ++s) {
        const int startX = x() + 15 + static_cast<int>(s) * legendWidth;
        fl_color(series_[s].color);
        fl_line(startX, legendY - 4, startX + 14, legendY - 4);
        fl_color(FL_BLACK);
        fl_draw(series_[s].name.c_str(), startX + 18, legendY);
    }
}

BenchmarkPanel::BenchmarkPanel(int x, int y, int w, int h)
    : Fl_Group(x, y, w, h),
      runButton_(0),
      progress_(0),
      browser_(0),
      lineCountChart_(0),
      lineLengthChart_(0),
      circleCountChart_(0),
      circleRadiusChart_(0),
      status_(0) {
    begin();
    box(FL_FLAT_BOX);
    color(FL_BACKGROUND_COLOR);

    runButton_ = new Fl_Button(x + 10, y + 10, 330, 28,
                               "Запустить замер: 100 000 линий и 50 000 окружностей");
    runButton_->callback(RunCallback, this);

    progress_ = new Fl_Progress(x + 350, y + 10, w - 360, 28);
    progress_->minimum(0.0f);
    progress_->maximum(100.0f);
    progress_->value(0.0f);

    status_ = new Fl_Box(x + 10, y + 42, w - 20, 20,
                         "Замер учитывает только генерацию растра, без отрисовки интерфейса.");
    status_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    status_->labelsize(11);

    browser_ = new Fl_Browser(x + 10, y + 66, w - 20, 130);
    browser_->type(FL_HOLD_BROWSER);
    browser_->textsize(11);
    static const int widths[] = {110, 220, 70, 80, 90, 110, 0};
    browser_->column_widths(widths);
    browser_->column_char('\t');

    const int chartWidth = (w - 30) / 2;
    const int chartHeight = 250;
    lineCountChart_ = new BenchmarkChart(x + 10, y + 206, chartWidth, chartHeight,
                                         "Линии: время от числа примитивов");
    lineLengthChart_ = new BenchmarkChart(x + 20 + chartWidth, y + 206, chartWidth,
                                          chartHeight,
                                          "Линии: время от длины");
    circleCountChart_ = new BenchmarkChart(x + 10, y + 466, chartWidth, chartHeight,
                                           "Окружности: время от числа примитивов");
    circleRadiusChart_ = new BenchmarkChart(x + 20 + chartWidth, y + 466, chartWidth,
                                            chartHeight,
                                            "Окружности: время от радиуса");

    end();
}

void BenchmarkPanel::RunCallback(Fl_Widget*, void* data) {
    static_cast<BenchmarkPanel*>(data)->RunBenchmark();
}

void BenchmarkPanel::RunBenchmark() {
    if (!runButton_->active()) {
        return;
    }
    runButton_->deactivate();
    browser_->clear();
    browser_->add("Идёт измерение...");
    progress_->value(0.0f);
    status_->label("Замер: 0%");
    Fl::check();

    const std::vector<BenchmarkResult> results = Benchmark::RunStandard(
        false,
        [this](int percent) {
            progress_->value(static_cast<float>(percent));
            char text[64];
            std::snprintf(text, sizeof(text), "Замер: %d%%", percent);
            status_->copy_label(text);
            status_->redraw();
            Fl::check();
        });

    FillBrowser(results);
    UpdateCharts(results);
    progress_->value(100.0f);
    status_->label("Замер завершён. Данные готовы для отчёта.");
    runButton_->activate();
    Fl::check();
}

void BenchmarkPanel::FillBrowser(const std::vector<BenchmarkResult>& results) {
    browser_->clear();
    browser_->add("Серия\tАлгоритм\tN\tПараметр\tВремя, мс\tмкс/примитив");
    for (std::size_t i = 0; i < results.size(); ++i) {
        std::ostringstream line;
        line << results[i].kind << "\t"
             << results[i].algorithm << "\t"
             << results[i].count << "\t"
             << results[i].length << "\t"
             << FormatNumber(results[i].milliseconds, 3) << "\t"
             << FormatNumber(results[i].microsecondsPerPrimitive, 3);
        browser_->add(line.str().c_str());
    }
}

std::vector<ChartSeries> BenchmarkPanel::BuildSeries(
    const std::vector<BenchmarkResult>& results,
    const std::string& kind,
    bool lines,
    bool useLength) const {
    std::vector<ChartSeries> series;
    const char* lineNames[4] = {"Пошаговый", "ЦДА", "Брезенхем", "Ву"};
    const char* circleNames[2] = {"Брезенхем (окружность)", "Кастл-Питвей (эллипс)"};
    const Fl_Color lineColors[4] = {FL_DARK_GREEN, FL_BLUE, FL_RED, FL_DARK_MAGENTA};
    const Fl_Color circleColors[2] = {FL_BLUE, FL_DARK_GREEN};
    const int count = lines ? 4 : 2;
    const char* const* names = lines ? lineNames : circleNames;
    const Fl_Color* colors = lines ? lineColors : circleColors;

    for (int a = 0; a < count; ++a) {
        ChartSeries current;
        current.name = names[a];
        current.color = colors[a];
        for (std::size_t i = 0; i < results.size(); ++i) {
            if (results[i].kind == kind && results[i].algorithm == names[a]) {
                current.x.push_back(static_cast<double>(
                    useLength ? results[i].length : results[i].count));
                current.y.push_back(results[i].milliseconds);
            }
        }
        if (!current.x.empty()) {
            series.push_back(current);
        }
    }
    return series;
}

void BenchmarkPanel::UpdateCharts(const std::vector<BenchmarkResult>& results) {
    lineCountChart_->SetData(BuildSeries(results, "line-count", true, false),
                             "Число линий", "Время, мс");
    lineLengthChart_->SetData(BuildSeries(results, "line-length", true, true),
                              "Длина линии, пикс.", "Время, мс");
    circleCountChart_->SetData(BuildSeries(results, "circle-count", false, false),
                               "Число окружностей", "Время, мс");
    circleRadiusChart_->SetData(BuildSeries(results, "circle-radius", false, true),
                                "Радиус, пикс.", "Время, мс");
}
