#include "core/Scene.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace clip {

namespace {

Point MakePoint(double x, double y) {
    return Point(x, y);
}

Contour MakeContour(const std::vector<Point>& points, bool hole) {
    Contour contour;
    contour.points = points;
    contour.hole = hole;
    return contour;
}

bool IsFinitePoint(const Point& point) {
    return std::isfinite(point.x) && std::isfinite(point.y);
}

}

Scene::Scene() : window(-60.0, -40.0, 60.0, 40.0), segments(), polygons(), sourcePath() {
}

bool Scene::HasPolygons() const {
    return !polygons.empty();
}

bool Scene::HasSegments() const {
    return !segments.empty();
}

Bounds Scene::ContentBounds() const {
    bool hasValue = false;
    Bounds result(window.xmin, window.ymin, window.xmax, window.ymax);
    for (std::size_t i = 0; i < segments.size(); ++i) {
        const Bounds bounds = SegmentBounds(segments[i], 0.0);
        result = hasValue ? UnionBounds(result, bounds) : bounds;
        hasValue = true;
    }
    for (std::size_t i = 0; i < polygons.size(); ++i) {
        if (polygons[i].points.empty()) {
            continue;
        }
        const Bounds bounds = PointsBounds(polygons[i].points);
        result = hasValue ? UnionBounds(result, bounds) : bounds;
        hasValue = true;
    }
    if (!hasValue) {
        result = Bounds(window.xmin, window.ymin, window.xmax, window.ymax);
    }
    const double dx = std::max(1.0, result.xmax - result.xmin);
    const double dy = std::max(1.0, result.ymax - result.ymin);
    result.xmin -= dx * 0.12;
    result.xmax += dx * 0.12;
    result.ymin -= dy * 0.12;
    result.ymax += dy * 0.12;
    return result;
}

void Scene::Clear() {
    segments.clear();
    polygons.clear();
    sourcePath.clear();
}

bool Scene::AddSegment(const Segment& segment) {
    if (!IsFinitePoint(segment.a) || !IsFinitePoint(segment.b)) {
        return false;
    }
    segments.push_back(segment);
    sourcePath.clear();
    return true;
}

bool Scene::AddPolygon(const std::vector<Point>& points, bool hole) {
    if (points.size() < 3) {
        return false;
    }
    for (std::size_t i = 0; i < points.size(); ++i) {
        if (!IsFinitePoint(points[i])) {
            return false;
        }
    }
    polygons.push_back(MakeContour(points, hole));
    sourcePath.clear();
    return true;
}

bool Scene::RemoveLastSegment() {
    if (segments.empty()) {
        return false;
    }
    segments.pop_back();
    sourcePath.clear();
    return true;
}

bool Scene::RemoveLastPolygon() {
    if (polygons.empty()) {
        return false;
    }
    polygons.pop_back();
    sourcePath.clear();
    return true;
}

void Scene::AddExampleLines() {
    window = Rect(-50.0, -30.0, 50.0, 30.0);
    segments.clear();

    segments.push_back(Segment(MakePoint(-95.0, -10.0), MakePoint(95.0, 12.0)));
    segments.push_back(Segment(MakePoint(-80.0, 45.0), MakePoint(85.0, -43.0)));
    segments.push_back(Segment(MakePoint(-20.0, -50.0), MakePoint(20.0, 50.0)));
    segments.push_back(Segment(MakePoint(-90.0, 22.0), MakePoint(-15.0, 22.0)));
    segments.push_back(Segment(MakePoint(12.0, -40.0), MakePoint(12.0, 55.0)));
    segments.push_back(Segment(MakePoint(-100.0, -60.0), MakePoint(-70.0, -42.0)));
    segments.push_back(Segment(MakePoint(55.0, 50.0), MakePoint(110.0, 78.0)));
    segments.push_back(Segment(MakePoint(-50.0, -30.0), MakePoint(-20.0, -5.0)));
    segments.push_back(Segment(MakePoint(50.0, 30.0), MakePoint(50.0, 30.0)));
    segments.push_back(Segment(MakePoint(-50.0, 30.0), MakePoint(-20.0, 18.0)));
    segments.push_back(Segment(MakePoint(-80.0, -30.0), MakePoint(-25.0, -30.0)));
    segments.push_back(Segment(MakePoint(20.0, 70.0), MakePoint(42.0, 30.0)));
    segments.push_back(Segment(MakePoint(-18.0, -52.0), MakePoint(8.0, 52.0)));
    segments.push_back(Segment(MakePoint(-72.0, -12.0), MakePoint(76.0, 8.0)));
    polygons.clear();
    sourcePath.clear();
}

void Scene::AddExamplePolygon() {
    window = Rect(-55.0, -38.0, 55.0, 38.0);
    segments.clear();
    polygons.clear();

    std::vector<Point> triangle;
    triangle.push_back(MakePoint(-80.0, -45.0));
    triangle.push_back(MakePoint(85.0, -20.0));
    triangle.push_back(MakePoint(15.0, 62.0));
    polygons.push_back(MakeContour(triangle, false));

    std::vector<Point> hexagon;
    hexagon.push_back(MakePoint(-38.0, -50.0));
    hexagon.push_back(MakePoint(24.0, -46.0));
    hexagon.push_back(MakePoint(52.0, -8.0));
    hexagon.push_back(MakePoint(30.0, 34.0));
    hexagon.push_back(MakePoint(-18.0, 44.0));
    hexagon.push_back(MakePoint(-48.0, 12.0));
    polygons.push_back(MakeContour(hexagon, false));

    std::vector<Point> pentagon;
    pentagon.push_back(MakePoint(42.0, -34.0));
    pentagon.push_back(MakePoint(102.0, 8.0));
    pentagon.push_back(MakePoint(78.0, 58.0));
    pentagon.push_back(MakePoint(22.0, 44.0));
    pentagon.push_back(MakePoint(8.0, -6.0));
    polygons.push_back(MakeContour(pentagon, false));

    sourcePath.clear();
}

void Scene::AddExampleHoles() {
    window = Rect(-60.0, -45.0, 60.0, 45.0);
    segments.clear();
    polygons.clear();

    std::vector<Point> outer;
    outer.push_back(MakePoint(-105.0, -55.0));
    outer.push_back(MakePoint(100.0, -50.0));
    outer.push_back(MakePoint(108.0, 58.0));
    outer.push_back(MakePoint(-92.0, 52.0));
    polygons.push_back(MakeContour(outer, false));

    std::vector<Point> hole;
    hole.push_back(MakePoint(-72.0, -24.0));
    hole.push_back(MakePoint(70.0, -30.0));
    hole.push_back(MakePoint(64.0, 30.0));
    hole.push_back(MakePoint(-66.0, 24.0));
    polygons.push_back(MakeContour(hole, true));

    std::vector<Point> island;
    island.push_back(MakePoint(-18.0, -9.0));
    island.push_back(MakePoint(16.0, -6.0));
    island.push_back(MakePoint(14.0, 11.0));
    island.push_back(MakePoint(-20.0, 10.0));
    polygons.push_back(MakeContour(island, false));

    sourcePath.clear();
}

void Scene::AddExampleSelfIntersection() {
    window = Rect(-50.0, -40.0, 50.0, 40.0);
    segments.clear();
    polygons.clear();

    std::vector<Point> star;
    star.push_back(MakePoint(-82.0, 18.0));
    star.push_back(MakePoint(64.0, 62.0));
    star.push_back(MakePoint(-58.0, -42.0));
    star.push_back(MakePoint(78.0, -32.0));
    star.push_back(MakePoint(-20.0, 70.0));
    star.push_back(MakePoint(8.0, -72.0));
    star.push_back(MakePoint(96.0, 14.0));
    star.push_back(MakePoint(-88.0, -22.0));
    polygons.push_back(MakeContour(star, false));

    std::vector<Point> bow;
    bow.push_back(MakePoint(-40.0, -20.0));
    bow.push_back(MakePoint(35.0, 25.0));
    bow.push_back(MakePoint(35.0, -22.0));
    bow.push_back(MakePoint(-40.0, 22.0));
    polygons.push_back(MakeContour(bow, false));

    sourcePath.clear();
}

void Scene::AddRandomLines(int count, unsigned seed) {
    const Bounds bounds(-150.0, -100.0, 150.0, 100.0);
    segments = GenerateRandomSegments(count, bounds, seed);
    polygons.clear();
    window = Rect(-55.0, -40.0, 55.0, 40.0);
    sourcePath.clear();
}

void Scene::AddRandomShortLines(int count, unsigned seed) {
    const Bounds bounds(-150.0, -100.0, 150.0, 100.0);
    segments = GenerateRandomShortSegments(count, bounds, 9.0, seed);
    polygons.clear();
    window = Rect(-55.0, -40.0, 55.0, 40.0);
    sourcePath.clear();
}

std::vector<Segment> GenerateRandomSegments(int count, const Bounds& bounds,
                                            unsigned seed) {
    std::vector<Segment> result;
    if (count <= 0) {
        return result;
    }
    result.reserve(static_cast<std::size_t>(count));
    std::mt19937 generator(seed);
    std::uniform_real_distribution<double> xDistribution(bounds.xmin, bounds.xmax);
    std::uniform_real_distribution<double> yDistribution(bounds.ymin, bounds.ymax);
    for (int i = 0; i < count; ++i) {
        Point a(xDistribution(generator), yDistribution(generator));
        Point b(xDistribution(generator), yDistribution(generator));
        result.push_back(Segment(a, b));
    }
    return result;
}

std::vector<Segment> GenerateRandomShortSegments(int count, const Bounds& bounds,
                                                 double maxLength, unsigned seed) {
    std::vector<Segment> result;
    if (count <= 0) {
        return result;
    }
    result.reserve(static_cast<std::size_t>(count));
    std::mt19937 generator(seed);
    std::uniform_real_distribution<double> xDistribution(bounds.xmin, bounds.xmax);
    std::uniform_real_distribution<double> yDistribution(bounds.ymin, bounds.ymax);
    std::uniform_real_distribution<double> angleDistribution(0.0, 6.283185307179586);
    std::uniform_real_distribution<double> lengthDistribution(0.15, maxLength);
    for (int i = 0; i < count; ++i) {
        const Point a(xDistribution(generator), yDistribution(generator));
        const double angle = angleDistribution(generator);
        const double length = lengthDistribution(generator);
        const Point b(a.x + std::cos(angle) * length,
                      a.y + std::sin(angle) * length);
        result.push_back(Segment(a, b));
    }
    return result;
}

}
