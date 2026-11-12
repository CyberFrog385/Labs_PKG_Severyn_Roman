#include "core/Geometry.h"

#include <algorithm>
#include <cmath>

namespace clip {

Point::Point() : x(0.0), y(0.0) {
}

Point::Point(double px, double py) : x(px), y(py) {
}

Segment::Segment() {
}

Segment::Segment(const Point& first, const Point& second) : a(first), b(second) {
}

Rect::Rect() : xmin(0.0), ymin(0.0), xmax(0.0), ymax(0.0) {
}

Rect::Rect(double left, double bottom, double right, double top)
    : xmin(left), ymin(bottom), xmax(right), ymax(top) {
}

double Rect::Width() const {
    return xmax - xmin;
}

double Rect::Height() const {
    return ymax - ymin;
}

Point Rect::Center() const {
    return Point((xmin + xmax) * 0.5, (ymin + ymax) * 0.5);
}

Contour::Contour() : hole(false) {
}

Bounds::Bounds() : xmin(0.0), ymin(0.0), xmax(0.0), ymax(0.0) {
}

Bounds::Bounds(double left, double bottom, double right, double top)
    : xmin(left), ymin(bottom), xmax(right), ymax(top) {
}

bool NearlyEqual(double a, double b) {
    return std::fabs(a - b) <= kEpsilon;
}

bool NearlyEqualPoint(const Point& a, const Point& b) {
    return NearlyEqual(a.x, b.x) && NearlyEqual(a.y, b.y);
}

bool LessEps(double a, double b) {
    return a < b - kEpsilon;
}

bool GreaterEps(double a, double b) {
    return a > b + kEpsilon;
}

double Clamp(double value, double low, double high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

double Cross(const Point& a, const Point& b) {
    return a.x * b.y - a.y * b.x;
}

double Dot(const Point& a, const Point& b) {
    return a.x * b.x + a.y * b.y;
}

double DistanceSquared(const Point& a, const Point& b) {
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    return dx * dx + dy * dy;
}

double DistancePointToSegment(const Point& p, const Point& a, const Point& b) {
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const double lengthSquared = dx * dx + dy * dy;
    if (lengthSquared <= kEpsilon * kEpsilon) {
        return std::sqrt(DistanceSquared(p, a));
    }
    double t = ((p.x - a.x) * dx + (p.y - a.y) * dy) / lengthSquared;
    t = Clamp(t, 0.0, 1.0);
    const Point nearest(a.x + dx * t, a.y + dy * t);
    return std::sqrt(DistanceSquared(p, nearest));
}

Point operator+(const Point& a, const Point& b) {
    return Point(a.x + b.x, a.y + b.y);
}

Point operator-(const Point& a, const Point& b) {
    return Point(a.x - b.x, a.y - b.y);
}

Point operator*(const Point& a, double value) {
    return Point(a.x * value, a.y * value);
}

Rect NormalizedRect(const Rect& rect) {
    Rect result;
    result.xmin = std::min(rect.xmin, rect.xmax);
    result.xmax = std::max(rect.xmin, rect.xmax);
    result.ymin = std::min(rect.ymin, rect.ymax);
    result.ymax = std::max(rect.ymin, rect.ymax);
    return result;
}

Bounds NormalizedBounds(const Bounds& bounds) {
    Bounds result;
    result.xmin = std::min(bounds.xmin, bounds.xmax);
    result.xmax = std::max(bounds.xmin, bounds.xmax);
    result.ymin = std::min(bounds.ymin, bounds.ymax);
    result.ymax = std::max(bounds.ymin, bounds.ymax);
    return result;
}

bool RectContains(const Rect& rect, const Point& point) {
    return point.x >= rect.xmin - kEpsilon && point.x <= rect.xmax + kEpsilon &&
           point.y >= rect.ymin - kEpsilon && point.y <= rect.ymax + kEpsilon;
}

bool RectContainsTolerant(const Rect& rect, const Point& point, double tolerance) {
    return point.x >= rect.xmin - tolerance && point.x <= rect.xmax + tolerance &&
           point.y >= rect.ymin - tolerance && point.y <= rect.ymax + tolerance;
}

bool BoundsOverlap(const Bounds& a, const Bounds& b) {
    return !(a.xmax < b.xmin - kEpsilon || a.xmin > b.xmax + kEpsilon ||
             a.ymax < b.ymin - kEpsilon || a.ymin > b.ymax + kEpsilon);
}

Bounds SegmentBounds(const Segment& segment, double tolerance) {
    Bounds result;
    result.xmin = std::min(segment.a.x, segment.b.x) - tolerance;
    result.xmax = std::max(segment.a.x, segment.b.x) + tolerance;
    result.ymin = std::min(segment.a.y, segment.b.y) - tolerance;
    result.ymax = std::max(segment.a.y, segment.b.y) + tolerance;
    return result;
}

Bounds PointsBounds(const std::vector<Point>& points) {
    if (points.empty()) {
        return Bounds();
    }
    Bounds result(points[0].x, points[0].y, points[0].x, points[0].y);
    for (std::size_t i = 1; i < points.size(); ++i) {
        result.xmin = std::min(result.xmin, points[i].x);
        result.xmax = std::max(result.xmax, points[i].x);
        result.ymin = std::min(result.ymin, points[i].y);
        result.ymax = std::max(result.ymax, points[i].y);
    }
    return result;
}

Bounds UnionBounds(const Bounds& a, const Bounds& b) {
    return Bounds(std::min(a.xmin, b.xmin), std::min(a.ymin, b.ymin),
                  std::max(a.xmax, b.xmax), std::max(a.ymax, b.ymax));
}

bool PointOnSegment(const Point& p, const Point& a, const Point& b, double tolerance) {
    if (std::fabs(Cross(b - a, p - a)) > tolerance * std::max(1.0, std::sqrt(DistanceSquared(a, b)))) {
        return false;
    }
    return p.x >= std::min(a.x, b.x) - tolerance && p.x <= std::max(a.x, b.x) + tolerance &&
           p.y >= std::min(a.y, b.y) - tolerance && p.y <= std::max(a.y, b.y) + tolerance;
}

bool SegmentIntersection(const Point& a, const Point& b,
                         const Point& c, const Point& d,
                         Point& result, double& t, double& u) {
    const Point r = b - a;
    const Point s = d - c;
    const double denominator = Cross(r, s);
    if (std::fabs(denominator) <= kEpsilon) {
        return false;
    }
    const Point difference = c - a;
    t = Cross(difference, s) / denominator;
    u = Cross(difference, r) / denominator;
    if (t < -kEpsilon || t > 1.0 + kEpsilon ||
        u < -kEpsilon || u > 1.0 + kEpsilon) {
        return false;
    }
    result.x = a.x + r.x * t;
    result.y = a.y + r.y * t;
    return true;
}

bool PointOnPolygonBoundary(const Point& point, const std::vector<Point>& polygon) {
    if (polygon.size() < 2) {
        return false;
    }
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Point& a = polygon[i];
        const Point& b = polygon[(i + 1) % polygon.size()];
        if (PointOnSegment(point, a, b, kEpsilon)) {
            return true;
        }
    }
    return false;
}

bool PointInPolygon(const Point& point, const std::vector<Point>& polygon) {
    if (polygon.size() < 3) {
        return false;
    }
    if (PointOnPolygonBoundary(point, polygon)) {
        return true;
    }
    bool inside = false;
    for (std::size_t i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++) {
        const Point& a = polygon[i];
        const Point& b = polygon[j];
        const bool aAbove = a.y > point.y + kEpsilon;
        const bool bAbove = b.y > point.y + kEpsilon;
        if (aAbove != bAbove) {
            const double x = a.x + (point.y - a.y) * (b.x - a.x) / (b.y - a.y);
            if (point.x < x) {
                inside = !inside;
            }
        }
    }
    return inside;
}

double PolygonSignedArea(const std::vector<Point>& polygon) {
    if (polygon.size() < 3) {
        return 0.0;
    }
    double area = 0.0;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Point& a = polygon[i];
        const Point& b = polygon[(i + 1) % polygon.size()];
        area += a.x * b.y - b.x * a.y;
    }
    return area * 0.5;
}

void MakeCounterClockwise(std::vector<Point>& polygon) {
    if (PolygonSignedArea(polygon) < 0.0) {
        std::reverse(polygon.begin(), polygon.end());
    }
}

Point SegmentPoint(const Segment& segment, double t) {
    return Point(segment.a.x + (segment.b.x - segment.a.x) * t,
                 segment.a.y + (segment.b.y - segment.a.y) * t);
}

}
