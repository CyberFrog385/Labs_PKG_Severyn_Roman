#include "core/RasterEngine.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

int AbsInt(int value) {
    return value < 0 ? -value : value;
}

long long AbsLong(long long value) {
    return value < 0 ? -value : value;
}

void PlotCircle8(IRasterTarget& target, int cx, int cy, int x, int y) {
    target.SetPixel(cx + x, cy + y, 1.0);
    target.SetPixel(cx - x, cy + y, 1.0);
    target.SetPixel(cx + x, cy - y, 1.0);
    target.SetPixel(cx - x, cy - y, 1.0);
    target.SetPixel(cx + y, cy + x, 1.0);
    target.SetPixel(cx - y, cy + x, 1.0);
    target.SetPixel(cx + y, cy - x, 1.0);
    target.SetPixel(cx - y, cy - x, 1.0);
}

int ConicOctant(long long dfdx, long long dfdy) {
    int octant = 0;
    if (dfdx < 0) {
        octant = 7;
        dfdx = -dfdx;
    }
    if (dfdy > 0) {
        octant ^= 3;
        dfdy = -dfdy;
    }
    if (dfdx > -dfdy) {
        octant ^= 1;
    }
    return ++octant;
}

void ConicDraw(IRasterTarget& target,
               long long xs, long long ys,
               long long xe, long long ye,
               long long A, long long B, long long C,
               long long D, long long E, long long F) {
    int octant = ConicOctant(D, E);
    int octantCount = 8;
    if (xs != xe || ys != ye) {
        const long long x = xe - xs;
        const long long y = ye - ys;
        const long long dSdx = 2 * A * x + B * y + D;
        const long long dSdy = B * x + 2 * C * y + E;
        octantCount = ConicOctant(dSdx, dSdy) - octant;
        if (octantCount < 0) {
            octantCount += 8;
        }
    }

    long long dxdiag = 1;
    long long dydiag = 1;
    long long dxsquare = 0;
    long long dysquare = 0;

    if ((octant + 1) & 4) {
        D = -D;
        dxdiag = -1;
    }
    if ((octant - 1) & 4) {
        E = -E;
        dydiag = -1;
    }
    if ((octant - 1) & 2) {
        B = -B;
    }

    if (octant & 2) {
        dysquare = dydiag;
        std::swap(A, C);
        std::swap(D, E);
    } else {
        dxsquare = dxdiag;
    }

    A *= 4;
    B *= 4;
    C *= 4;
    D *= 4;
    E *= 4;
    F *= 4;

    long long d = A + B / 2 + C / 4 + D + E / 2 + F;
    long long u = A + B / 2 + D;
    long long v = A + B / 2 + D + E;
    long long k1 = 2 * A;
    long long k2 = 2 * A + B;
    long long k3 = 2 * A + 2 * B + 2 * C;

    if (!(octant & 1)) {
        d = -d;
        u = -u;
        v = -v;
        k1 = -k1;
        k2 = -k2;
        k3 = -k3;
    }

    long long x = xs;
    long long y = ys;
    int pixelCount = -1;

    for (;;) {
        if (!octantCount) {
            if (octant & 2) {
                pixelCount = static_cast<int>(1 + AbsLong(ye - y));
            } else {
                pixelCount = static_cast<int>(1 + AbsLong(xe - x));
            }
        }

        while ((u > 0 || (octant & 1)) && (v < 0 || ((octant & 1) == 0))) {
            target.SetPixel(static_cast<int>(x), static_cast<int>(y), 1.0);
            if (--pixelCount == 0) {
                return;
            }

            if (d < 0) {
                x += dxsquare;
                y += dysquare;
                u += k1;
                v += k2;
                d += u;
            } else {
                x += dxdiag;
                y += dydiag;
                u += k2;
                v += k3;
                d += v;
            }
        }

        if (--octantCount < 0) {
            RasterEngine::BresenhamLine(target,
                                        static_cast<int>(x), static_cast<int>(y),
                                        static_cast<int>(xe), static_cast<int>(ye));
            return;
        }

        if (++octant & 1) {
            d = -d - u + v - k1 + k2;
            v = -2 * u + v - k1 + k2;
            u = -u - k1 + k2;
            k3 = -4 * k1 + 4 * k2 - k3;
            k2 = -2 * k1 + k2;
            k1 = -k1;
            std::swap(dxdiag, dydiag);
            dxdiag = -dxdiag;
        } else {
            d = -d + u - v / 2 + k2 / 2 - 3 * k3 / 8;
            u = u - v + k2 / 2 - k3 / 2;
            v = -v + k2 - k3 / 2;
            k1 = -k1 + 2 * k2 - k3;
            k2 = k2 - k3;
            k3 = -k3;
            std::swap(dxsquare, dysquare);
            dxsquare = -dxsquare;
        }
    }
}

}

void RasterEngine::StepByStepLine(IRasterTarget& target, int x1, int y1, int x2, int y2) {
    const int dx = x2 - x1;
    const int dy = y2 - y1;
    const int steps = std::max(AbsInt(dx), AbsInt(dy));
    if (steps == 0) {
        target.SetPixel(x1, y1, 1.0);
        return;
    }
    for (int i = 0; i <= steps; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(steps);
        const double x = static_cast<double>(x1) + static_cast<double>(dx) * t;
        const double y = static_cast<double>(y1) + static_cast<double>(dy) * t;
        target.SetPixel(static_cast<int>(std::floor(x + 0.5)),
                        static_cast<int>(std::floor(y + 0.5)), 1.0);
    }
}

void RasterEngine::DDALine(IRasterTarget& target, int x1, int y1, int x2, int y2) {
    const int dx = x2 - x1;
    const int dy = y2 - y1;
    const int steps = std::max(AbsInt(dx), AbsInt(dy));
    if (steps == 0) {
        target.SetPixel(x1, y1, 1.0);
        return;
    }

    const double xInc = static_cast<double>(dx) / static_cast<double>(steps);
    const double yInc = static_cast<double>(dy) / static_cast<double>(steps);
    double x = static_cast<double>(x1);
    double y = static_cast<double>(y1);

    for (int i = 0; i <= steps; ++i) {
        target.SetPixel(static_cast<int>(std::floor(x + 0.5)),
                        static_cast<int>(std::floor(y + 0.5)), 1.0);
        x += xInc;
        y += yInc;
    }
    target.SetPixel(x2, y2, 1.0);
}

void RasterEngine::BresenhamLine(IRasterTarget& target, int x1, int y1, int x2, int y2) {
    int x = x1;
    int y = y1;
    const int dx = AbsInt(x2 - x1);
    const int dy = AbsInt(y2 - y1);
    const int sx = x1 < x2 ? 1 : -1;
    const int sy = y1 < y2 ? 1 : -1;

    if (dx >= dy) {
        int error = dx / 2;
        for (;;) {
            target.SetPixel(x, y, 1.0);
            if (x == x2 && y == y2) {
                break;
            }
            error -= dy;
            if (error < 0) {
                y += sy;
                error += dx;
            }
            x += sx;
        }
    } else {
        int error = dy / 2;
        for (;;) {
            target.SetPixel(x, y, 1.0);
            if (x == x2 && y == y2) {
                break;
            }
            error -= dx;
            if (error < 0) {
                x += sx;
                error += dy;
            }
            y += sy;
        }
    }
}

void RasterEngine::WuLine(IRasterTarget& target, int x1, int y1, int x2, int y2) {
    if (x1 == x2 && y1 == y2) {
        target.SetPixel(x1, y1, 1.0);
        return;
    }

    const bool steep = AbsInt(y2 - y1) > AbsInt(x2 - x1);
    if (steep) {
        std::swap(x1, y1);
        std::swap(x2, y2);
    }
    if (x1 > x2) {
        std::swap(x1, x2);
        std::swap(y1, y2);
    }

    const int dx = x2 - x1;
    const double gradient = static_cast<double>(y2 - y1) / static_cast<double>(dx);
    double intery = static_cast<double>(y1) + gradient;

    target.SetPixel(steep ? y1 : x1, steep ? x1 : y1, 1.0);
    for (int x = x1 + 1; x < x2; ++x) {
        const int y = static_cast<int>(std::floor(intery));
        const double fraction = intery - static_cast<double>(y);
        const double first = 1.0 - fraction;
        const double second = fraction;
        if (steep) {
            target.SetPixel(y, x, first);
            target.SetPixel(y + 1, x, second);
        } else {
            target.SetPixel(x, y, first);
            target.SetPixel(x, y + 1, second);
        }
        intery += gradient;
    }
    target.SetPixel(steep ? y2 : x2, steep ? x2 : y2, 1.0);
}

void RasterEngine::BresenhamCircle(IRasterTarget& target, int cx, int cy, int radius) {
    int r = AbsInt(radius);
    int x = 0;
    int y = r;
    int decision = 3 - 2 * r;

    while (x <= y) {
        PlotCircle8(target, cx, cy, x, y);
        if (decision < 0) {
            decision += 4 * x + 6;
        } else {
            decision += 4 * (x - y) + 10;
            --y;
        }
        ++x;
    }
}

void RasterEngine::CastlePitewayEllipse(IRasterTarget& target, int cx, int cy, int rx, int ry) {
    long long radiusX = AbsInt(rx);
    long long radiusY = AbsInt(ry);

    if (radiusX == 0 && radiusY == 0) {
        target.SetPixel(cx, cy, 1.0);
        return;
    }
    if (radiusX == 0) {
        BresenhamLine(target, cx, cy - static_cast<int>(radiusY),
                      cx, cy + static_cast<int>(radiusY));
        return;
    }
    if (radiusY == 0) {
        BresenhamLine(target, cx - static_cast<int>(radiusX), cy,
                      cx + static_cast<int>(radiusX), cy);
        return;
    }

    const long long xp = radiusX;
    const long long yp = 0;
    const long long xq = 0;
    const long long yq = radiusY;
    const long long cross = xp * yq - xq * yp;

    const long long A = yp * yp + yq * yq;
    const long long B = -2 * (xp * yp + xq * yq);
    const long long C = xp * xp + xq * xq;
    const long long D = 2 * yq * cross;
    const long long E = -2 * xq * cross;
    const long long F = 0;

    const long long startX = static_cast<long long>(cx) + radiusX;
    const long long startY = static_cast<long long>(cy);
    ConicDraw(target, startX, startY, startX, startY, A, B, C, D, E, F);
}
