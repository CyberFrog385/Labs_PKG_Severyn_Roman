#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>

#include "core/Benchmark.h"
#include "core/ClipAlgorithms.h"
#include "core/Geometry.h"
#include "core/PolygonClipper.h"
#include "core/Scene.h"
#include "core/SceneIO.h"
#include "core/SpatialIndex.h"

namespace {

using clip::Benchmark;
using clip::Bounds;
using clip::ClipStats;
using clip::Contour;
using clip::LineBenchmarkRow;
using clip::LineClipAlgorithm;
using clip::LineClipResult;
using clip::LineClipper;
using clip::Point;
using clip::PolygonClipper;
using clip::Rect;
using clip::Scene;
using clip::SceneIO;
using clip::Segment;
using clip::SpatialIndex;
using clip::TreeBenchmarkRow;

bool SameEndpoint(const Point& a, const Point& b, double tolerance) {
    return std::fabs(a.x - b.x) <= tolerance && std::fabs(a.y - b.y) <= tolerance;
}

bool CheckLineCase(const Segment& segment, const Rect& window,
                   bool expectedVisible, const Point& expectedA,
                   const Point& expectedB, const std::string& name) {
    const LineClipAlgorithm algorithms[3] = {
        clip::LINE_SUTHERLAND_COHEN,
        clip::LINE_LIANG_BARSKY,
        clip::LINE_MIDPOINT
    };
    for (int i = 0; i < 3; ++i) {
        const LineClipResult result = LineClipper::Clip(segment, window, algorithms[i]);
        if (result.visible != expectedVisible) {
            std::cerr << "FAIL line visible: " << name << " / "
                      << LineClipper::AlgorithmName(algorithms[i]) << '\n';
            return false;
        }
        if (expectedVisible &&
            (!SameEndpoint(result.a, expectedA, 0.01) ||
             !SameEndpoint(result.b, expectedB, 0.01))) {
            std::cerr << "FAIL line endpoint: " << name << " / "
                      << LineClipper::AlgorithmName(algorithms[i])
                      << " got (" << result.a.x << ',' << result.a.y << ")-("
                      << result.b.x << ',' << result.b.y << ")\n";
            return false;
        }
    }
    return true;
}

bool CheckLineClip() {
    const Rect window(-5.0, -5.0, 5.0, 5.0);
    bool ok = true;
    ok = CheckLineCase(Segment(Point(-10.0, 0.0), Point(10.0, 0.0)), window,
                       true, Point(-5.0, 0.0), Point(5.0, 0.0),
                       "horizontal") && ok;
    ok = CheckLineCase(Segment(Point(0.0, -10.0), Point(0.0, 10.0)), window,
                       true, Point(0.0, -5.0), Point(0.0, 5.0),
                       "vertical") && ok;
    ok = CheckLineCase(Segment(Point(-10.0, -10.0), Point(10.0, 10.0)), window,
                       true, Point(-5.0, -5.0), Point(5.0, 5.0),
                       "diagonal") && ok;
    ok = CheckLineCase(Segment(Point(-1.0, -1.0), Point(1.0, 1.0)), window,
                       true, Point(-1.0, -1.0), Point(1.0, 1.0),
                       "inside") && ok;
    ok = CheckLineCase(Segment(Point(6.0, 6.0), Point(9.0, 9.0)), window,
                       false, Point(), Point(), "outside") && ok;
    ok = CheckLineCase(Segment(Point(-5.0, -5.0), Point(-5.0, -5.0)), window,
                       true, Point(-5.0, -5.0), Point(-5.0, -5.0),
                       "zero at corner") && ok;
    ok = CheckLineCase(Segment(Point(-5.0, 0.0), Point(5.0, 0.0)), window,
                       true, Point(-5.0, 0.0), Point(5.0, 0.0),
                       "boundary") && ok;
    ok = CheckLineCase(Segment(Point(-6.0, 6.0), Point(6.0, -6.0)), window,
                       true, Point(-5.0, 5.0), Point(5.0, -5.0),
                       "opposite diagonal") && ok;
    ok = CheckLineCase(Segment(Point(-6.0, 0.0), Point(6.0, 0.0)), window,
                       true, Point(-5.0, 0.0), Point(5.0, 0.0),
                       "through center") && ok;
    ok = CheckLineCase(Segment(Point(-10.0, -5.0), Point(10.0, -5.0)), window,
                       true, Point(-5.0, -5.0), Point(5.0, -5.0),
                       "bottom boundary") && ok;
    ok = CheckLineCase(Segment(Point(5.0, -10.0), Point(5.0, 10.0)), window,
                       true, Point(5.0, -5.0), Point(5.0, 5.0),
                       "right boundary") && ok;
    ok = CheckLineCase(Segment(Point(0.0, 0.0), Point(0.0, 0.0)), window,
                       true, Point(0.0, 0.0), Point(0.0, 0.0),
                       "zero inside") && ok;
    ok = CheckLineCase(Segment(Point(8.0, 8.0), Point(8.0, 8.0)), window,
                       false, Point(), Point(), "zero outside") && ok;
    return ok;
}

double ClippedArea(const std::vector<Contour>& contours) {
    double area = 0.0;
    for (std::size_t i = 0; i < contours.size(); ++i) {
        const double contourArea = std::fabs(clip::PolygonSignedArea(contours[i].points));
        area += contours[i].hole ? -contourArea : contourArea;
    }
    return area;
}

bool CheckPolygonClip() {
    const Rect window(5.0, 5.0, 15.0, 15.0);
    bool ok = true;

    Contour square;
    square.points.push_back(Point(0.0, 0.0));
    square.points.push_back(Point(10.0, 0.0));
    square.points.push_back(Point(10.0, 10.0));
    square.points.push_back(Point(0.0, 10.0));
    const std::vector<Contour> partial = PolygonClipper::ClipContour(square, window);
    if (std::fabs(ClippedArea(partial) - 25.0) > 0.01) {
        std::cerr << "FAIL polygon partial, area=" << ClippedArea(partial) << '\n';
        ok = false;
    }

    const Rect insideWindow(-5.0, -5.0, 15.0, 15.0);
    const std::vector<Contour> inside = PolygonClipper::ClipContour(square, insideWindow);
    if (std::fabs(ClippedArea(inside) - 100.0) > 0.01) {
        std::cerr << "FAIL polygon inside, area=" << ClippedArea(inside) << '\n';
        ok = false;
    }

    const Rect outsideWindow(20.0, 20.0, 30.0, 30.0);
    const std::vector<Contour> outside = PolygonClipper::ClipContour(square, outsideWindow);
    if (!outside.empty()) {
        std::cerr << "FAIL polygon outside\n";
        ok = false;
    }

    const Rect coverWindow(-2.0, -2.0, 5.0, 5.0);
    const std::vector<Contour> covered = PolygonClipper::ClipContour(square, coverWindow);
    if (std::fabs(ClippedArea(covered) - 25.0) > 0.01) {
        std::cerr << "FAIL polygon covered, area=" << ClippedArea(covered) << '\n';
        ok = false;
    }

    std::vector<Contour> withHole;
    withHole.push_back(square);
    Contour hole;
    hole.hole = true;
    hole.points.push_back(Point(2.0, 2.0));
    hole.points.push_back(Point(8.0, 2.0));
    hole.points.push_back(Point(8.0, 8.0));
    hole.points.push_back(Point(2.0, 8.0));
    withHole.push_back(hole);
    const std::vector<Contour> holed = PolygonClipper::Clip(withHole, insideWindow);
    if (std::fabs(ClippedArea(holed) - 64.0) > 0.01) {
        std::cerr << "FAIL polygon hole, area=" << ClippedArea(holed) << '\n';
        ok = false;
    }

    Contour star;
    star.points.push_back(Point(-8.0, 2.0));
    star.points.push_back(Point(8.0, 6.0));
    star.points.push_back(Point(-6.0, -7.0));
    star.points.push_back(Point(7.0, -5.0));
    star.points.push_back(Point(-2.0, 9.0));
    star.points.push_back(Point(1.0, -9.0));
    const std::vector<Contour> selfIntersected =
        PolygonClipper::ClipContour(star, Rect(-5.0, -5.0, 5.0, 5.0));
    if (selfIntersected.empty()) {
        std::cerr << "FAIL polygon self-intersection\n";
        ok = false;
    }

    Contour uShape;
    uShape.points.push_back(Point(-10.0, -5.0));
    uShape.points.push_back(Point(10.0, -5.0));
    uShape.points.push_back(Point(10.0, 5.0));
    uShape.points.push_back(Point(6.0, 5.0));
    uShape.points.push_back(Point(6.0, -1.0));
    uShape.points.push_back(Point(-6.0, -1.0));
    uShape.points.push_back(Point(-6.0, 5.0));
    uShape.points.push_back(Point(-10.0, 5.0));
    const std::vector<Contour> split =
        PolygonClipper::ClipContour(uShape, Rect(-9.0, 0.0, 9.0, 4.0));
    if (split.size() != 2 || std::fabs(ClippedArea(split) - 24.0) > 0.01) {
        std::cerr << "FAIL polygon split, contours=" << split.size()
                  << " area=" << ClippedArea(split) << '\n';
        ok = false;
    }

    Contour diamond;
    diamond.points.push_back(Point(0.0, 5.0));
    diamond.points.push_back(Point(5.0, 0.0));
    diamond.points.push_back(Point(10.0, 5.0));
    diamond.points.push_back(Point(5.0, 10.0));
    const std::vector<Contour> vertexTouch =
        PolygonClipper::ClipContour(diamond, Rect(5.0, 5.0, 15.0, 15.0));
    if (std::fabs(ClippedArea(vertexTouch) - 12.5) > 0.01) {
        std::cerr << "FAIL polygon vertex touch, area="
                  << ClippedArea(vertexTouch) << '\n';
        ok = false;
    }

    return ok;
}

bool CheckSpatialIndex() {
    const Bounds bounds(-100.0, -100.0, 100.0, 100.0);
    const std::vector<Segment> segments =
        clip::GenerateRandomSegments(5000, bounds, 12345u);
    SpatialIndex index;
    index.Build(segments, bounds, 8, 16);
    const Rect query(-15.0, -12.0, 18.0, 16.0);

    std::vector<int> indexed;
    index.Query(query, indexed);

    std::vector<int> direct;
    for (std::size_t i = 0; i < segments.size(); ++i) {
        if (!clip::AabbReject(segments[i], query)) {
            direct.push_back(static_cast<int>(i));
        }
    }

    if (indexed != direct) {
        std::cerr << "FAIL spatial index: indexed=" << indexed.size()
                  << " direct=" << direct.size() << '\n';
        return false;
    }
    return true;
}

bool CheckSceneEditing() {
    Scene scene;
    scene.Clear();
    bool ok = true;

    if (!scene.AddSegment(Segment(Point(0.0, 0.0), Point(10.0, 10.0))) ||
        scene.segments.size() != 1) {
        std::cerr << "FAIL scene add segment\n";
        ok = false;
    }
    if (scene.AddSegment(Segment(Point(std::numeric_limits<double>::quiet_NaN(), 0.0),
                                Point(1.0, 1.0)))) {
        std::cerr << "FAIL scene reject non-finite segment\n";
        ok = false;
    }

    std::vector<Point> triangle;
    triangle.push_back(Point(0.0, 0.0));
    triangle.push_back(Point(10.0, 0.0));
    triangle.push_back(Point(5.0, 10.0));
    if (!scene.AddPolygon(triangle, false) || scene.polygons.size() != 1) {
        std::cerr << "FAIL scene add polygon\n";
        ok = false;
    }

    std::vector<Point> twoPoints;
    twoPoints.push_back(Point(0.0, 0.0));
    twoPoints.push_back(Point(1.0, 1.0));
    if (scene.AddPolygon(twoPoints, false)) {
        std::cerr << "FAIL scene reject short polygon\n";
        ok = false;
    }

    if (!scene.RemoveLastSegment() || !scene.segments.empty()) {
        std::cerr << "FAIL scene remove last segment\n";
        ok = false;
    }
    if (!scene.RemoveLastPolygon() || !scene.polygons.empty()) {
        std::cerr << "FAIL scene remove last polygon\n";
        ok = false;
    }
    if (scene.RemoveLastSegment()) {
        std::cerr << "FAIL scene remove empty segments\n";
        ok = false;
    }
    if (scene.RemoveLastPolygon()) {
        std::cerr << "FAIL scene remove empty polygons\n";
        ok = false;
    }
    return ok;
}

bool SelfTest() {
    const bool lineOk = CheckLineClip();
    const bool polygonOk = CheckPolygonClip();
    const bool treeOk = CheckSpatialIndex();
    const bool sceneOk = CheckSceneEditing();
    if (lineOk && polygonOk && treeOk && sceneOk) {
        std::cout << "OK: all self-tests passed\n";
        return true;
    }
    return false;
}

std::vector<Rect> MakeQueries(const Bounds& bounds, int count, unsigned seed) {
    std::vector<Rect> queries;
    std::mt19937 generator(seed);
    std::uniform_real_distribution<double> xDistribution(bounds.xmin, bounds.xmax);
    std::uniform_real_distribution<double> yDistribution(bounds.ymin, bounds.ymax);
    const double width = (bounds.xmax - bounds.xmin) * 0.18;
    const double height = (bounds.ymax - bounds.ymin) * 0.18;
    for (int i = 0; i < count; ++i) {
        const double x = xDistribution(generator);
        const double y = yDistribution(generator);
        queries.push_back(Rect(x - width * 0.5, y - height * 0.5,
                               x + width * 0.5, y + height * 0.5));
    }
    return queries;
}

void PrintLineBenchmark(const std::vector<Segment>& segments, const Rect& window) {
    const std::vector<LineBenchmarkRow> rows =
        Benchmark::RunLineBenchmark(segments, window);
    std::cout << "algorithm;multiplications;divisions;visible;milliseconds\n";
    for (std::size_t i = 0; i < rows.size(); ++i) {
        std::cout << LineClipper::AlgorithmName(rows[i].algorithm) << ';'
                  << rows[i].multiplications << ';'
                  << rows[i].divisions << ';'
                  << rows[i].visibleCount << ';'
                  << rows[i].milliseconds << '\n';
    }
}

void PrintTreeBenchmark(const std::vector<Segment>& segments, const Bounds& bounds,
                        const std::vector<Rect>& queries, int bucketSize,
                        int repeats) {
    std::vector<int> depths;
    depths.push_back(4);
    depths.push_back(6);
    depths.push_back(8);
    depths.push_back(10);
    depths.push_back(12);
    const std::vector<TreeBenchmarkRow> rows = Benchmark::RunTreeBenchmark(
        segments, bounds, queries, depths, bucketSize, repeats);
    std::cout << "depth;bucket;nodes;matches;build_ms;direct_ms;indexed_ms;avg_query_ms;speedup\n";
    for (std::size_t i = 0; i < rows.size(); ++i) {
        std::cout << rows[i].depth << ';'
                  << rows[i].bucketSize << ';'
                  << rows[i].nodeCount << ';'
                  << rows[i].matchCount << ';'
                  << rows[i].buildMilliseconds << ';'
                  << rows[i].directMilliseconds << ';'
                  << rows[i].indexedMilliseconds << ';'
                  << rows[i].averageIndexedMilliseconds << ';'
                  << rows[i].speedup << '\n';
    }
}

bool ExportReportData(const std::string& directory) {
    const Bounds bounds(-150.0, -100.0, 150.0, 100.0);
    const Rect window(-55.0, -40.0, 55.0, 40.0);
    const std::vector<Rect> queries = MakeQueries(bounds, 200, 777u);

    const std::vector<Segment> lineSegments =
        clip::GenerateRandomSegments(20000, bounds, 1001u);

    std::ofstream lineFile((directory + "/line_comparison.csv").c_str());
    if (!lineFile) {
        std::cerr << "Cannot write line_comparison.csv\n";
        return false;
    }
    const std::vector<LineBenchmarkRow> lineRows =
        Benchmark::RunLineBenchmark(lineSegments, window);
    lineFile << "algorithm;multiplications;divisions;visible;milliseconds\n";
    for (std::size_t i = 0; i < lineRows.size(); ++i) {
        lineFile << LineClipper::AlgorithmName(lineRows[i].algorithm) << ';'
                 << lineRows[i].multiplications << ';'
                 << lineRows[i].divisions << ';'
                 << lineRows[i].visibleCount << ';'
                 << lineRows[i].milliseconds << '\n';
    }

    const std::vector<Segment> depthSegments =
        clip::GenerateRandomShortSegments(100000, bounds, 9.0, 2002u);
    std::vector<int> depths;
    depths.push_back(4);
    depths.push_back(6);
    depths.push_back(8);
    depths.push_back(10);
    depths.push_back(12);
    const std::vector<TreeBenchmarkRow> depthRows = Benchmark::RunTreeBenchmark(
        depthSegments, bounds, queries, depths, 16, 5);

    std::ofstream depthFile((directory + "/tree_depth.csv").c_str());
    if (!depthFile) {
        std::cerr << "Cannot write tree_depth.csv\n";
        return false;
    }
    depthFile << "depth;bucket;nodes;matches;build_ms;direct_ms;indexed_ms;avg_query_ms;speedup\n";
    for (std::size_t i = 0; i < depthRows.size(); ++i) {
        depthFile << depthRows[i].depth << ';'
                  << depthRows[i].bucketSize << ';'
                  << depthRows[i].nodeCount << ';'
                  << depthRows[i].matchCount << ';'
                  << depthRows[i].buildMilliseconds << ';'
                  << depthRows[i].directMilliseconds << ';'
                  << depthRows[i].indexedMilliseconds << ';'
                  << depthRows[i].averageIndexedMilliseconds << ';'
                  << depthRows[i].speedup << '\n';
    }

    std::ofstream densityFile((directory + "/tree_density.csv").c_str());
    if (!densityFile) {
        std::cerr << "Cannot write tree_density.csv\n";
        return false;
    }
    densityFile << "segments;depth;nodes;direct_ms;indexed_ms;avg_query_ms;speedup\n";
    const int counts[6] = {5000, 10000, 25000, 50000, 100000, 200000};
    for (int i = 0; i < 6; ++i) {
        const std::vector<Segment> segments =
            clip::GenerateRandomShortSegments(counts[i], bounds, 9.0, 3000u + static_cast<unsigned>(i));
        std::vector<int> oneDepth;
        oneDepth.push_back(8);
        const std::vector<TreeBenchmarkRow> rows = Benchmark::RunTreeBenchmark(
            segments, bounds, queries, oneDepth, 16, 3);
        if (!rows.empty()) {
            densityFile << counts[i] << ';'
                        << rows[0].depth << ';'
                        << rows[0].nodeCount << ';'
                        << rows[0].directMilliseconds << ';'
                        << rows[0].indexedMilliseconds << ';'
                        << rows[0].averageIndexedMilliseconds << ';'
                        << rows[0].speedup << '\n';
        }
    }

    const std::vector<Segment> largeSegments =
        clip::GenerateRandomShortSegments(500000, bounds, 9.0, 4004u);
    std::vector<int> largeDepths;
    largeDepths.push_back(10);
    largeDepths.push_back(12);
    const std::vector<TreeBenchmarkRow> largeRows = Benchmark::RunTreeBenchmark(
        largeSegments, bounds, queries, largeDepths, 32, 1);

    std::ofstream largeFile((directory + "/tree_large.csv").c_str());
    if (!largeFile) {
        std::cerr << "Cannot write tree_large.csv\n";
        return false;
    }
    largeFile << "depth;bucket;nodes;matches;build_ms;direct_ms;indexed_ms;avg_query_ms;speedup\n";
    for (std::size_t i = 0; i < largeRows.size(); ++i) {
        largeFile << largeRows[i].depth << ';'
                  << largeRows[i].bucketSize << ';'
                  << largeRows[i].nodeCount << ';'
                  << largeRows[i].matchCount << ';'
                  << largeRows[i].buildMilliseconds << ';'
                  << largeRows[i].directMilliseconds << ';'
                  << largeRows[i].indexedMilliseconds << ';'
                  << largeRows[i].averageIndexedMilliseconds << ';'
                  << largeRows[i].speedup << '\n';
    }

    std::cout << "Report data written to " << directory << '\n';
    return true;
}

bool SaveExample(const std::string& name, const std::string& path) {
    Scene scene;
    if (name == "lines") {
        scene.AddExampleLines();
    } else if (name == "polygon") {
        scene.AddExamplePolygon();
    } else if (name == "holes") {
        scene.AddExampleHoles();
    } else if (name == "self") {
        scene.AddExampleSelfIntersection();
    } else if (name == "large") {
        scene.AddRandomShortLines(500000, 1701u);
    } else {
        std::cerr << "Unknown example: " << name << '\n';
        return false;
    }
    std::string error;
    if (!SceneIO::Save(path, scene, error)) {
        std::cerr << error << '\n';
        return false;
    }
    std::cout << "Saved " << path << '\n';
    return true;
}

}

int main(int argc, char** argv) {
    std::string command;
    if (argc > 1) {
        command = argv[1];
    }

    if (command.empty() || command == "--self-test") {
        return SelfTest() ? 0 : 1;
    }

    if (command == "--line-benchmark") {
        const Bounds bounds(-150.0, -100.0, 150.0, 100.0);
        const std::vector<Segment> segments =
            clip::GenerateRandomSegments(20000, bounds, 1001u);
        PrintLineBenchmark(segments, Rect(-55.0, -40.0, 55.0, 40.0));
        return 0;
    }

    if (command == "--tree-benchmark") {
        const Bounds bounds(-150.0, -100.0, 150.0, 100.0);
        const std::vector<Segment> segments =
            clip::GenerateRandomShortSegments(100000, bounds, 9.0, 2002u);
        const std::vector<Rect> queries = MakeQueries(bounds, 200, 777u);
        PrintTreeBenchmark(segments, bounds, queries, 16, 5);
        return 0;
    }

    if (command == "--report-data") {
        if (argc <= 2) {
            std::cerr << "Usage: ClippingBench --report-data <directory>\n";
            return 1;
        }
        return ExportReportData(argv[2]) ? 0 : 1;
    }

    if (command == "--save-example") {
        if (argc <= 3) {
            std::cerr << "Usage: ClippingBench --save-example <name> <file>\n";
            return 1;
        }
        return SaveExample(argv[2], argv[3]) ? 0 : 1;
    }

    std::cerr << "Commands: --self-test, --line-benchmark, --tree-benchmark, "
                 "--report-data <dir>, --save-example <name> <file>\n";
    return 1;
}
