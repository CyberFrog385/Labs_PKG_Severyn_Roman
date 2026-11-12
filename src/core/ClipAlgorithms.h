#ifndef CLIPPING_CLIPALGORITHMS_H
#define CLIPPING_CLIPALGORITHMS_H

#include "core/Geometry.h"

namespace clip {

enum LineClipAlgorithm {
    LINE_SUTHERLAND_COHEN = 0,
    LINE_LIANG_BARSKY = 1,
    LINE_MIDPOINT = 2
};

struct ClipStats {
    long long multiplications;
    long long divisions;

    ClipStats();
    void Reset();
};

struct LineClipResult {
    bool visible;
    Point a;
    Point b;
    ClipStats stats;

    LineClipResult();
};

class LineClipper {
public:
    static LineClipResult Clip(const Segment& segment, const Rect& window,
                               LineClipAlgorithm algorithm);
    static LineClipResult SutherlandCohen(const Segment& segment, const Rect& window);
    static LineClipResult LiangBarsky(const Segment& segment, const Rect& window);
    static LineClipResult Midpoint(const Segment& segment, const Rect& window);
    static const char* AlgorithmName(LineClipAlgorithm algorithm);
};

}

#endif
