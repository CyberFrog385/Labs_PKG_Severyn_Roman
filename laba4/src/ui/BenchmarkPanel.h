#ifndef LABA4_BENCHMARKPANEL_H
#define LABA4_BENCHMARKPANEL_H

#include <string>
#include <vector>

#include <FL/Fl_Browser.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Progress.H>
#include <FL/Fl_Widget.H>

#include "core/Benchmark.h"

struct ChartSeries {
    std::string name;
    std::vector<double> x;
    std::vector<double> y;
    Fl_Color color;
};

class BenchmarkChart : public Fl_Widget {
public:
    BenchmarkChart(int x, int y, int w, int h, const char* title);

    void SetData(const std::vector<ChartSeries>& series,
                 const std::string& xLabel,
                 const std::string& yLabel);
    void draw() override;

private:
    std::string title_;
    std::string xLabel_;
    std::string yLabel_;
    std::vector<ChartSeries> series_;
};

class BenchmarkPanel : public Fl_Group {
public:
    BenchmarkPanel(int x, int y, int w, int h);

private:
    static void RunCallback(Fl_Widget* widget, void* data);
    void RunBenchmark();
    void FillBrowser(const std::vector<BenchmarkResult>& results);
    void UpdateCharts(const std::vector<BenchmarkResult>& results);
    std::vector<ChartSeries> BuildSeries(const std::vector<BenchmarkResult>& results,
                                         const std::string& kind,
                                         bool lines,
                                         bool useLength) const;

    Fl_Button* runButton_;
    Fl_Progress* progress_;
    Fl_Browser* browser_;
    BenchmarkChart* lineCountChart_;
    BenchmarkChart* lineLengthChart_;
    BenchmarkChart* circleCountChart_;
    BenchmarkChart* circleRadiusChart_;
    Fl_Widget* status_;
};

#endif
