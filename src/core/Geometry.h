#ifndef CLIPPING_GEOMETRY_H
#define CLIPPING_GEOMETRY_H

#include <vector>

namespace clip {

const double kEpsilon = 1e-7;

struct Point {
    double x;
    double y;

    Point();
    Point(double px, double py);
};

struct Segment {
    Point a;
    Point b;

    Segment();
    Segment(const Point& first, const Point& second);
};

struct Rect {
    double xmin;
    double ymin;
    double xmax;
    double ymax;

    Rect();
    Rect(double left, double bottom, double right, double top);

    double Width() const;
    double Height() const;
    Point Center() const;
};

struct Contour {
    std::vector<Point> points;
    bool hole;

    Contour();
};

struct Bounds {
    double xmin;
    double ymin;
    double xmax;
    double ymax;

    Bounds();
    Bounds(double left, double bottom, double right, double top);
};

bool NearlyEqual(double a, double b);
bool NearlyEqualPoint(const Point& a, const Point& b);
bool LessEps(double a, double b);
bool GreaterEps(double a, double b);

double Clamp(double value, double low, double high);
double Cross(const Point& a, const Point& b);
double Dot(const Point& a, const Point& b);
double DistanceSquared(const Point& a, const Point& b);
double DistancePointToSegment(const Point& p, const Point& a, const Point& b);

Point operator+(const Point& a, const Point& b);
Point operator-(const Point& a, const Point& b);
Point operator*(const Point& a, double value);

Rect NormalizedRect(const Rect& rect);
Bounds NormalizedBounds(const Bounds& bounds);
bool RectContains(const Rect& rect, const Point& point);
bool RectContainsTolerant(const Rect& rect, const Point& point, double tolerance);
bool BoundsOverlap(const Bounds& a, const Bounds& b);
Bounds SegmentBounds(const Segment& segment, double tolerance);
Bounds PointsBounds(const std::vector<Point>& points);
Bounds UnionBounds(const Bounds& a, const Bounds& b);

bool PointOnSegment(const Point& p, const Point& a, const Point& b, double tolerance);
bool SegmentIntersection(const Point& a, const Point& b,
                         const Point& c, const Point& d,
                         Point& result, double& t, double& u);
bool PointInPolygon(const Point& point, const std::vector<Point>& polygon);
bool PointOnPolygonBoundary(const Point& point, const std::vector<Point>& polygon);
double PolygonSignedArea(const std::vector<Point>& polygon);
void MakeCounterClockwise(std::vector<Point>& polygon);
Point SegmentPoint(const Segment& segment, double t);

}

#endif
