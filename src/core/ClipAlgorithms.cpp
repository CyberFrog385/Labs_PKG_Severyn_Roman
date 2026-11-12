#include "core/ClipAlgorithms.h"

#include <algorithm>
#include <cmath>

namespace clip {

namespace {

enum OutCode {
    CODE_INSIDE = 0,
    CODE_LEFT = 1,
    CODE_RIGHT = 2,
    CODE_BOTTOM = 4,
    CODE_TOP = 8
};

int ComputeOutCode(const Point& point, const Rect& window) {
    int code = CODE_INSIDE;
    if (point.x < window.xmin - kEpsilon) {
        code |= CODE_LEFT;
    } else if (point.x > window.xmax + kEpsilon) {
        code |= CODE_RIGHT;
    }
    if (point.y < window.ymin - kEpsilon) {
        code |= CODE_BOTTOM;
    } else if (point.y > window.ymax + kEpsilon) {
        code |= CODE_TOP;
    }
    return code;
}

void AddMultiplication(ClipStats& stats) {
    ++stats.multiplications;
}

void AddDivision(ClipStats& stats) {
    ++stats.divisions;
}

struct MidpointState {
    const Segment* segment;
    const Rect* window;
    double tmin;
    double tmax;
    bool any;
    ClipStats stats;
};

bool MidpointRecursive(MidpointState& state,
                       const Point& a, const Point& b,
                       double t0, double t1,
                       int depth) {
    const int codeA = ComputeOutCode(a, *state.window);
    const int codeB = ComputeOutCode(b, *state.window);

    if ((codeA | codeB) == 0) {
        state.tmin = std::min(state.tmin, t0);
        state.tmax = std::max(state.tmax, t1);
        state.any = true;
        return true;
    }
    if ((codeA & codeB) != 0) {
        return false;
    }
    if (depth >= 44 || (t1 - t0) <= 1e-12) {
        AddMultiplication(state.stats);
        const Point middle((a.x + b.x) * 0.5, (a.y + b.y) * 0.5);
        AddMultiplication(state.stats);
        AddMultiplication(state.stats);
        if (ComputeOutCode(middle, *state.window) == 0) {
            state.tmin = std::min(state.tmin, t0);
            state.tmax = std::max(state.tmax, t1);
            state.any = true;
            return true;
        }
        return false;
    }

    const double tm = (t0 + t1) * 0.5;
    AddMultiplication(state.stats);
    const Point middle((a.x + b.x) * 0.5, (a.y + b.y) * 0.5);
    AddMultiplication(state.stats);
    AddMultiplication(state.stats);

    const bool first = MidpointRecursive(state, a, middle, t0, tm, depth + 1);
    const bool second = MidpointRecursive(state, middle, b, tm, t1, depth + 1);
    return first || second;
}

}

ClipStats::ClipStats() : multiplications(0), divisions(0) {
}

void ClipStats::Reset() {
    multiplications = 0;
    divisions = 0;
}

LineClipResult::LineClipResult()
    : visible(false), a(), b(), stats() {
}

LineClipResult LineClipper::Clip(const Segment& segment, const Rect& window,
                                 LineClipAlgorithm algorithm) {
    if (algorithm == LINE_LIANG_BARSKY) {
        return LiangBarsky(segment, window);
    }
    if (algorithm == LINE_MIDPOINT) {
        return Midpoint(segment, window);
    }
    return SutherlandCohen(segment, window);
}

const char* LineClipper::AlgorithmName(LineClipAlgorithm algorithm) {
    if (algorithm == LINE_LIANG_BARSKY) {
        return "Лианг-Барски";
    }
    if (algorithm == LINE_MIDPOINT) {
        return "Средней точки";
    }
    return "Сазерленд-Коэн";
}

LineClipResult LineClipper::SutherlandCohen(const Segment& segment, const Rect& window) {
    LineClipResult result;
    Point first = segment.a;
    Point second = segment.b;

    const double a = first.y - second.y;
    const double b = second.x - first.x;
    const double c = first.x * second.y - second.x * first.y;
    AddMultiplication(result.stats);
    AddMultiplication(result.stats);

    int codeFirst = ComputeOutCode(first, window);
    int codeSecond = ComputeOutCode(second, window);
    bool accepted = false;

    for (int iteration = 0; iteration < 12; ++iteration) {
        if ((codeFirst | codeSecond) == 0) {
            accepted = true;
            break;
        }
        if ((codeFirst & codeSecond) != 0) {
            break;
        }

        const int code = codeFirst != 0 ? codeFirst : codeSecond;
        Point intersection;

        if ((code & CODE_TOP) != 0) {
            if (std::fabs(a) <= kEpsilon) {
                break;
            }
            intersection.y = window.ymax;
            intersection.x = -(b * intersection.y + c) / a;
            AddMultiplication(result.stats);
            AddDivision(result.stats);
        } else if ((code & CODE_BOTTOM) != 0) {
            if (std::fabs(a) <= kEpsilon) {
                break;
            }
            intersection.y = window.ymin;
            intersection.x = -(b * intersection.y + c) / a;
            AddMultiplication(result.stats);
            AddDivision(result.stats);
        } else if ((code & CODE_RIGHT) != 0) {
            if (std::fabs(b) <= kEpsilon) {
                break;
            }
            intersection.x = window.xmax;
            intersection.y = -(a * intersection.x + c) / b;
            AddMultiplication(result.stats);
            AddDivision(result.stats);
        } else {
            if (std::fabs(b) <= kEpsilon) {
                break;
            }
            intersection.x = window.xmin;
            intersection.y = -(a * intersection.x + c) / b;
            AddMultiplication(result.stats);
            AddDivision(result.stats);
        }

        if (code == codeFirst) {
            first = intersection;
            codeFirst = ComputeOutCode(first, window);
        } else {
            second = intersection;
            codeSecond = ComputeOutCode(second, window);
        }
    }

    result.visible = accepted;
    result.a = first;
    result.b = second;
    return result;
}

LineClipResult LineClipper::LiangBarsky(const Segment& segment, const Rect& window) {
    LineClipResult result;

    const double dx = segment.b.x - segment.a.x;
    const double dy = segment.b.y - segment.a.y;
    const double p[4] = {-dx, dx, -dy, dy};
    const double q[4] = {
        segment.a.x - window.xmin,
        window.xmax - segment.a.x,
        segment.a.y - window.ymin,
        window.ymax - segment.a.y
    };

    double u1 = 0.0;
    double u2 = 1.0;
    bool visible = true;

    for (int i = 0; i < 4; ++i) {
        if (std::fabs(p[i]) <= kEpsilon) {
            if (q[i] < -kEpsilon) {
                visible = false;
                break;
            }
            continue;
        }

        const double r = q[i] / p[i];
        AddDivision(result.stats);

        if (p[i] < 0.0) {
            if (r > u2 + kEpsilon) {
                visible = false;
                break;
            }
            if (r > u1) {
                u1 = r;
            }
        } else {
            if (r < u1 - kEpsilon) {
                visible = false;
                break;
            }
            if (r < u2) {
                u2 = r;
            }
        }
    }

    if (!visible || u1 > u2 + kEpsilon) {
        result.visible = false;
        return result;
    }

    result.visible = true;
    result.a = segment.a;
    result.b = segment.b;

    if (u1 > 0.0) {
        result.a.x = segment.a.x + u1 * dx;
        result.a.y = segment.a.y + u1 * dy;
        AddMultiplication(result.stats);
        AddMultiplication(result.stats);
    }
    if (u2 < 1.0) {
        result.b.x = segment.a.x + u2 * dx;
        result.b.y = segment.a.y + u2 * dy;
        AddMultiplication(result.stats);
        AddMultiplication(result.stats);
    }
    return result;
}

LineClipResult LineClipper::Midpoint(const Segment& segment, const Rect& window) {
    LineClipResult result;

    if (DistanceSquared(segment.a, segment.b) <= kEpsilon * kEpsilon) {
        if (RectContains(window, segment.a)) {
            result.visible = true;
            result.a = segment.a;
            result.b = segment.a;
        }
        return result;
    }

    MidpointState state;
    state.segment = &segment;
    state.window = &window;
    state.tmin = 1.0;
    state.tmax = 0.0;
    state.any = false;

    MidpointRecursive(state, segment.a, segment.b, 0.0, 1.0, 0);

    if (!state.any || state.tmin > state.tmax + kEpsilon) {
        result.visible = false;
        return result;
    }

    double tmin = state.tmin;
    double tmax = state.tmax;

    if (tmin > 0.0 && !RectContains(window, segment.a)) {
        double low = 0.0;
        double high = tmin;
        for (int i = 0; i < 28; ++i) {
            const double middle = (low + high) * 0.5;
            AddMultiplication(result.stats);
            const Point point = SegmentPoint(segment, middle);
            AddMultiplication(result.stats);
            AddMultiplication(result.stats);
            if (RectContains(window, point)) {
                high = middle;
            } else {
                low = middle;
            }
        }
        tmin = high;
    }

    if (tmax < 1.0 && !RectContains(window, segment.b)) {
        double low = tmax;
        double high = 1.0;
        for (int i = 0; i < 28; ++i) {
            const double middle = (low + high) * 0.5;
            AddMultiplication(result.stats);
            const Point point = SegmentPoint(segment, middle);
            AddMultiplication(result.stats);
            AddMultiplication(result.stats);
            if (RectContains(window, point)) {
                low = middle;
            } else {
                high = middle;
            }
        }
        tmax = low;
    }

    result.stats.multiplications += state.stats.multiplications;
    result.stats.divisions += state.stats.divisions;

    result.visible = true;
    result.a = SegmentPoint(segment, tmin);
    result.b = SegmentPoint(segment, tmax);
    AddMultiplication(result.stats);
    AddMultiplication(result.stats);
    AddMultiplication(result.stats);
    AddMultiplication(result.stats);
    return result;
}

}
