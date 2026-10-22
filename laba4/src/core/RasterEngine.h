#ifndef LABA4_RASTERENGINE_H
#define LABA4_RASTERENGINE_H

#include "core/IRasterTarget.h"

class RasterEngine {
public:
    static void StepByStepLine(IRasterTarget& target, int x1, int y1, int x2, int y2);
    static void DDALine(IRasterTarget& target, int x1, int y1, int x2, int y2);
    static void BresenhamLine(IRasterTarget& target, int x1, int y1, int x2, int y2);
    static void WuLine(IRasterTarget& target, int x1, int y1, int x2, int y2);
    static void BresenhamCircle(IRasterTarget& target, int cx, int cy, int radius);
    static void CastlePitewayEllipse(IRasterTarget& target, int cx, int cy, int rx, int ry);

private:
    RasterEngine();
};

#endif
