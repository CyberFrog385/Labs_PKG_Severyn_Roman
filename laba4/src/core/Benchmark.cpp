#include "core/Benchmark.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <utility>

#include "core/PpmWriter.h"
#include "core/RasterEngine.h"
#include "core/VirtualGrid.h"

namespace {

const int kBenchWidth = 513;
const int kBenchHeight = 257;
const int kBenchOriginX = 256;
const int kBenchOriginY = 128;
const double kPi = 3.14159265358979323846;

struct Segment {
    int x1;
    int y1;
    int x2;
    int y2;
};

struct CirclePrimitive {
    int cx;
    int cy;
    int radius;
};

class Lcg {
public:
    explicit Lcg(unsigned int seed) : state_(seed ? seed : 1u) {}

    unsigned int Next() {
        state_ = state_ * 1664525u + 1013904223u;
        return state_;
    }

    double NextDouble() {
        return static_cast<double>(Next()) / 4294967296.0;
    }

    int Range(int low, int high) {
        if (high < low) {
            std::swap(low, high);
        }
        const int span = high - low + 1;
        return low + static_cast<int>(Next() % static_cast<unsigned int>(span));
    }

private:
    unsigned int state_;
};

int RoundToInt(double value) {
    return static_cast<int>(std::floor(value + 0.5));
}

void OctantDirection(Lcg& rng, int octant, int length, int& dx, int& dy) {
    const double angle = (static_cast<double>(octant) * 45.0 +
                          rng.NextDouble() * 45.0) * kPi / 180.0;
    dx = RoundToInt(std::cos(angle) * static_cast<double>(length));
    dy = RoundToInt(std::sin(angle) * static_cast<double>(length));
}

std::vector<Segment> MakeFan(int count, int maxLength, unsigned int seed) {
    Lcg rng(seed);
    std::vector<Segment> segments;
    segments.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const int octant = i % 8;
        const int length = rng.Range(8, std::max(8, maxLength));
        int dx = 0;
        int dy = 0;
        OctantDirection(rng, octant, length, dx, dy);
        Segment segment;
        segment.x1 = kBenchOriginX;
        segment.y1 = kBenchOriginY;
        segment.x2 = kBenchOriginX + dx;
        segment.y2 = kBenchOriginY + dy;
        segments.push_back(segment);
    }
    return segments;
}

std::vector<Segment> MakeLineLengthSeries(int count, int length, unsigned int seed) {
    Lcg rng(seed);
    std::vector<Segment> segments;
    segments.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        int dx = 0;
        int dy = 0;
        OctantDirection(rng, i % 8, length, dx, dy);
        Segment segment;
        segment.x1 = kBenchOriginX;
        segment.y1 = kBenchOriginY;
        segment.x2 = kBenchOriginX + dx;
        segment.y2 = kBenchOriginY + dy;
        segments.push_back(segment);
    }
    return segments;
}

std::vector<CirclePrimitive> MakeCircles(int count, int minRadius, int maxRadius,
                                         bool randomRadius, unsigned int seed) {
    Lcg rng(seed);
    std::vector<CirclePrimitive> circles;
    circles.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const int radius = randomRadius ? rng.Range(minRadius, maxRadius) : minRadius;
        const int marginX = radius + 2;
        const int marginY = std::max(radius, radius * 2 / 3) + 2;
        CirclePrimitive circle;
        circle.radius = radius;
        circle.cx = rng.Range(marginX, kBenchWidth - marginX - 3);
        circle.cy = rng.Range(marginY, kBenchHeight - marginY - 3);
        circles.push_back(circle);
    }
    return circles;
}

typedef void (*LineFunction)(IRasterTarget&, int, int, int, int);
typedef void (*CircleFunction)(IRasterTarget&, int, int, int);

void DrawCastlePiteway(IRasterTarget& target, int cx, int cy, int radius) {
    const int ry = std::max(2, radius * 2 / 3);
    RasterEngine::CastlePitewayEllipse(target, cx, cy, radius, ry);
}

double Median(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

double MeasureLines(const std::vector<Segment>& segments, LineFunction function, bool quick) {
    const int repetitions = quick ? 1 : 5;
    std::vector<double> totals;
    totals.reserve(static_cast<std::size_t>(repetitions));
    const std::size_t batchSize = 5000;

    for (int repetition = 0; repetition < repetitions; ++repetition) {
        VirtualGrid grid(kBenchWidth, kBenchHeight, kBenchOriginX, kBenchOriginY);
        grid.Clear();
        double totalMilliseconds = 0.0;
        for (std::size_t start = 0; start < segments.size(); start += batchSize) {
            const std::size_t finish = std::min(segments.size(), start + batchSize);
            const std::chrono::high_resolution_clock::time_point begin =
                std::chrono::high_resolution_clock::now();
            for (std::size_t i = start; i < finish; ++i) {
                function(grid, segments[i].x1, segments[i].y1,
                         segments[i].x2, segments[i].y2);
            }
            const std::chrono::high_resolution_clock::time_point end =
                std::chrono::high_resolution_clock::now();
            totalMilliseconds +=
                std::chrono::duration<double, std::milli>(end - begin).count();
        }
        totals.push_back(totalMilliseconds);
    }

    return Median(totals);
}

double MeasureCircles(const std::vector<CirclePrimitive>& circles,
                      CircleFunction function, bool quick) {
    const int repetitions = quick ? 1 : 5;
    std::vector<double> totals;
    totals.reserve(static_cast<std::size_t>(repetitions));
    const std::size_t batchSize = 5000;

    for (int repetition = 0; repetition < repetitions; ++repetition) {
        VirtualGrid grid(kBenchWidth, kBenchHeight, kBenchOriginX, kBenchOriginY);
        grid.Clear();
        double totalMilliseconds = 0.0;
        for (std::size_t start = 0; start < circles.size(); start += batchSize) {
            const std::size_t finish = std::min(circles.size(), start + batchSize);
            const std::chrono::high_resolution_clock::time_point begin =
                std::chrono::high_resolution_clock::now();
            for (std::size_t i = start; i < finish; ++i) {
                function(grid, circles[i].cx, circles[i].cy, circles[i].radius);
            }
            const std::chrono::high_resolution_clock::time_point end =
                std::chrono::high_resolution_clock::now();
            totalMilliseconds +=
                std::chrono::duration<double, std::milli>(end - begin).count();
        }
        totals.push_back(totalMilliseconds);
    }

    return Median(totals);
}

BenchmarkResult MakeResult(const std::string& kind, const std::string& algorithm,
                           int count, int length, double milliseconds) {
    BenchmarkResult result;
    result.kind = kind;
    result.algorithm = algorithm;
    result.count = count;
    result.length = length;
    result.milliseconds = milliseconds;
    result.microsecondsPerPrimitive =
        count > 0 ? milliseconds * 1000.0 / static_cast<double>(count) : 0.0;
    return result;
}

std::vector<std::pair<int, int> > CollectPixels(const VirtualGrid& grid, double threshold) {
    std::vector<std::pair<int, int> > pixels;
    for (int gy = 0; gy < grid.Height(); ++gy) {
        for (int gx = 0; gx < grid.Width(); ++gx) {
            if (grid.Cell(gx, gy) > threshold) {
                pixels.push_back(std::make_pair(gx - grid.OriginX(), gy - grid.OriginY()));
            }
        }
    }
    return pixels;
}

void AddCheck(bool passed, const std::string& name, bool& allPassed,
              std::ostringstream& report) {
    report << (passed ? "OK   " : "FAIL ") << name << "\n";
    if (!passed) {
        allPassed = false;
    }
}

bool CheckLineOctants(LineFunction function, double tolerance) {
    const int endpoints[8][2] = {
        {20, 8}, {8, 20}, {-8, 20}, {-20, 8},
        {-20, -8}, {-8, -20}, {8, -20}, {20, -8}
    };

    for (int octant = 0; octant < 8; ++octant) {
        const int x2 = endpoints[octant][0];
        const int y2 = endpoints[octant][1];
        VirtualGrid grid(81, 81, 40, 40);
        function(grid, 0, 0, x2, y2);
        if (!grid.IsWorldSet(0, 0) || !grid.IsWorldSet(x2, y2)) {
            return false;
        }

        const double length = std::sqrt(static_cast<double>(x2 * x2 + y2 * y2));
        const double denominator = static_cast<double>(x2 * x2 + y2 * y2);
        const std::vector<std::pair<int, int> > pixels = CollectPixels(grid, 0.0);
        if (pixels.empty()) {
            return false;
        }

        for (std::size_t i = 0; i < pixels.size(); ++i) {
            const int x = pixels[i].first;
            const int y = pixels[i].second;
            const double distance =
                std::abs(static_cast<double>(y2 * x - x2 * y)) / length;
            const double projection =
                static_cast<double>(x * x2 + y * y2) / denominator;
            if (distance > tolerance || projection < -0.1 || projection > 1.1) {
                return false;
            }
        }
    }
    return true;
}

bool CheckCircle() {
    VirtualGrid grid(61, 61, 30, 30);
    RasterEngine::BresenhamCircle(grid, 0, 0, 18);
    if (!grid.IsWorldSet(18, 0) || !grid.IsWorldSet(-18, 0) ||
        !grid.IsWorldSet(0, 18) || !grid.IsWorldSet(0, -18)) {
        return false;
    }

    const std::vector<std::pair<int, int> > pixels = CollectPixels(grid, 0.0);
    for (std::size_t i = 0; i < pixels.size(); ++i) {
        const int x = pixels[i].first;
        const int y = pixels[i].second;
        if (!grid.IsWorldSet(y, x) || !grid.IsWorldSet(-x, y) ||
            !grid.IsWorldSet(x, -y) || !grid.IsWorldSet(-x, -y) ||
            !grid.IsWorldSet(-y, x) || !grid.IsWorldSet(y, -x) ||
            !grid.IsWorldSet(-y, -x)) {
            return false;
        }
        const double error = std::abs(std::sqrt(static_cast<double>(x * x + y * y)) - 18.0);
        if (error > 0.8) {
            return false;
        }
    }
    return true;
}

bool CheckEllipse() {
    const int rx = 24;
    const int ry = 14;
    VirtualGrid grid(71, 51, 35, 25);
    RasterEngine::CastlePitewayEllipse(grid, 0, 0, rx, ry);
    if (!grid.IsWorldSet(rx, 0) || !grid.IsWorldSet(-rx, 0) ||
        !grid.IsWorldSet(0, ry) || !grid.IsWorldSet(0, -ry)) {
        return false;
    }

    const std::vector<std::pair<int, int> > pixels = CollectPixels(grid, 0.0);
    if (pixels.empty()) {
        return false;
    }
    for (std::size_t i = 0; i < pixels.size(); ++i) {
        const double x = static_cast<double>(pixels[i].first);
        const double y = static_cast<double>(pixels[i].second);
        const double value = (x * x) / (static_cast<double>(rx * rx)) +
                             (y * y) / (static_cast<double>(ry * ry));
        if (std::abs(value - 1.0) > 0.09) {
            return false;
        }
    }
    return true;
}

bool CheckWuCoverage() {
    VirtualGrid grid(41, 41, 20, 20);
    RasterEngine::WuLine(grid, 0, 0, 20, 10);
    for (int x = 1; x < 20; ++x) {
        const int y = x / 2;
        const double coverage = grid.WorldCell(x, y) + grid.WorldCell(x, y + 1);
        if (std::abs(coverage - 1.0) > 0.06) {
            return false;
        }
    }
    return true;
}

std::string JoinPath(const std::string& directory, const std::string& name) {
    if (directory.empty()) {
        return name;
    }
    const char last = directory[directory.size() - 1];
    if (last == '/' || last == '\\') {
        return directory + name;
    }
    return directory + "/" + name;
}

}

std::vector<BenchmarkResult> Benchmark::RunStandard(bool quick, ProgressCallback progress) {
    std::vector<BenchmarkResult> results;

    const std::vector<int> lineCounts = quick
        ? std::vector<int>{10000, 100000}
        : std::vector<int>{10000, 25000, 50000, 75000, 100000};
    const std::vector<int> circleCounts = quick
        ? std::vector<int>{1000, 10000}
        : std::vector<int>{5000, 10000, 25000, 50000};
    const std::vector<int> lineLengths = quick
        ? std::vector<int>{8, 32, 96}
        : std::vector<int>{8, 16, 32, 64, 96, 120};
    const std::vector<int> circleRadii = quick
        ? std::vector<int>{5, 20, 80}
        : std::vector<int>{5, 10, 20, 40, 80, 120};

    const int totalCases =
        static_cast<int>(4 * lineCounts.size() + 2 * circleCounts.size() +
                         4 * lineLengths.size() + 2 * circleRadii.size());
    int completed = 0;
    if (progress) {
        progress(0);
    }

    const char* lineNames[4] = {
        "Пошаговый", "ЦДА", "Брезенхем", "Ву"
    };
    const LineFunction lineFunctions[4] = {
        &RasterEngine::StepByStepLine,
        &RasterEngine::DDALine,
        &RasterEngine::BresenhamLine,
        &RasterEngine::WuLine
    };

    for (std::size_t c = 0; c < lineCounts.size(); ++c) {
        const int count = lineCounts[c];
        const std::vector<Segment> segments = MakeFan(count, 120, 7000u + static_cast<unsigned int>(count));
        for (int a = 0; a < 4; ++a) {
            const double milliseconds = MeasureLines(segments, lineFunctions[a], quick);
            results.push_back(MakeResult("line-count", lineNames[a], count, 0, milliseconds));
            ++completed;
            if (progress) {
                progress(completed * 100 / totalCases);
            }
        }
    }

    for (std::size_t l = 0; l < lineLengths.size(); ++l) {
        const int length = lineLengths[l];
        const int count = quick ? 5000 : 50000;
        const std::vector<Segment> segments =
            MakeLineLengthSeries(count, length, 8000u + static_cast<unsigned int>(length));
        for (int a = 0; a < 4; ++a) {
            const double milliseconds = MeasureLines(segments, lineFunctions[a], quick);
            results.push_back(MakeResult("line-length", lineNames[a], count, length, milliseconds));
            ++completed;
            if (progress) {
                progress(completed * 100 / totalCases);
            }
        }
    }

    const char* circleNames[2] = {
        "Брезенхем (окружность)", "Кастл-Питвей (эллипс)"
    };
    const CircleFunction circleFunctions[2] = {
        &RasterEngine::BresenhamCircle,
        &DrawCastlePiteway
    };

    for (std::size_t c = 0; c < circleCounts.size(); ++c) {
        const int count = circleCounts[c];
        const std::vector<CirclePrimitive> circles =
            MakeCircles(count, 5, 80, true, 9000u + static_cast<unsigned int>(count));
        for (int a = 0; a < 2; ++a) {
            const double milliseconds = MeasureCircles(circles, circleFunctions[a], quick);
            results.push_back(MakeResult("circle-count", circleNames[a], count, 0, milliseconds));
            ++completed;
            if (progress) {
                progress(completed * 100 / totalCases);
            }
        }
    }

    for (std::size_t r = 0; r < circleRadii.size(); ++r) {
        const int radius = circleRadii[r];
        const int count = quick ? 3000 : 20000;
        const std::vector<CirclePrimitive> circles =
            MakeCircles(count, radius, radius, false,
                        10000u + static_cast<unsigned int>(radius));
        for (int a = 0; a < 2; ++a) {
            const double milliseconds = MeasureCircles(circles, circleFunctions[a], quick);
            results.push_back(MakeResult("circle-radius", circleNames[a], count, radius, milliseconds));
            ++completed;
            if (progress) {
                progress(completed * 100 / totalCases);
            }
        }
    }

    if (progress) {
        progress(100);
    }
    return results;
}

bool Benchmark::WriteCsv(const std::string& path, const std::vector<BenchmarkResult>& results) {
    std::ofstream output(path.c_str());
    if (!output) {
        return false;
    }

    output << "kind,algorithm,count,length,time_ms,us_per_primitive\n";
    output << std::fixed << std::setprecision(6);
    for (std::size_t i = 0; i < results.size(); ++i) {
        output << results[i].kind << ","
               << results[i].algorithm << ","
               << results[i].count << ","
               << results[i].length << ","
               << results[i].milliseconds << ","
               << results[i].microsecondsPerPrimitive << "\n";
    }
    return output.good();
}

bool Benchmark::SelfCheck(std::string& reportText) {
    std::ostringstream report;
    bool allPassed = true;

    AddCheck(CheckLineOctants(&RasterEngine::StepByStepLine, 0.76),
             "Пошаговый алгоритм: 8 октантов", allPassed, report);
    AddCheck(CheckLineOctants(&RasterEngine::DDALine, 0.76),
             "ЦДА: 8 октантов", allPassed, report);
    AddCheck(CheckLineOctants(&RasterEngine::BresenhamLine, 0.76),
             "Брезенхем: 8 октантов", allPassed, report);
    AddCheck(CheckLineOctants(&RasterEngine::WuLine, 1.05),
             "Ву: 8 октантов", allPassed, report);
    AddCheck(CheckWuCoverage(), "Ву: суммарная интенсивность строки", allPassed, report);
    AddCheck(CheckCircle(), "Брезенхем: окружность и симметрия", allPassed, report);
    AddCheck(CheckEllipse(), "Кастл-Питвей: эллипс", allPassed, report);

    report << (allPassed ? "Самопроверка: OK" : "Самопроверка: FAIL") << "\n";
    reportText = report.str();
    return allPassed;
}

bool Benchmark::ExportExamples(const std::string& directory) {
    bool ok = true;
    VirtualGrid grid(61, 45, 30, 22);

    grid.Clear();
    RasterEngine::StepByStepLine(grid, -25, -12, 25, 12);
    ok = PpmWriter::WriteGrayscale(JoinPath(directory, "step_by_step.ppm"), grid, 8) && ok;

    grid.Clear();
    RasterEngine::DDALine(grid, -25, -12, 25, 12);
    ok = PpmWriter::WriteGrayscale(JoinPath(directory, "dda.ppm"), grid, 8) && ok;

    grid.Clear();
    RasterEngine::BresenhamLine(grid, -25, -12, 25, 12);
    ok = PpmWriter::WriteGrayscale(JoinPath(directory, "bresenham_line.ppm"), grid, 8) && ok;

    grid.Clear();
    RasterEngine::WuLine(grid, -25, -12, 25, 12);
    ok = PpmWriter::WriteGrayscale(JoinPath(directory, "wu_line.ppm"), grid, 8) && ok;

    grid.Clear();
    RasterEngine::BresenhamCircle(grid, 0, 0, 14);
    ok = PpmWriter::WriteGrayscale(JoinPath(directory, "bresenham_circle.ppm"), grid, 8) && ok;

    grid.Clear();
    RasterEngine::CastlePitewayEllipse(grid, 0, 0, 24, 14);
    ok = PpmWriter::WriteGrayscale(JoinPath(directory, "castle_piteway_ellipse.ppm"), grid, 8) && ok;

    return ok;
}
