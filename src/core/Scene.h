#ifndef CLIPPING_SCENE_H
#define CLIPPING_SCENE_H

#include <string>
#include <vector>

#include "core/Geometry.h"

namespace clip {

struct Scene {
    Rect window;
    std::vector<Segment> segments;
    std::vector<Contour> polygons;
    std::string sourcePath;

    Scene();

    bool HasPolygons() const;
    bool HasSegments() const;
    Bounds ContentBounds() const;
    void Clear();
    bool AddSegment(const Segment& segment);
    bool AddPolygon(const std::vector<Point>& points, bool hole);
    bool RemoveLastSegment();
    bool RemoveLastPolygon();
    void AddExampleLines();
    void AddExamplePolygon();
    void AddExampleHoles();
    void AddExampleSelfIntersection();
    void AddRandomLines(int count, unsigned seed);
    void AddRandomShortLines(int count, unsigned seed);
};

std::vector<Segment> GenerateRandomSegments(int count, const Bounds& bounds,
                                            unsigned seed);

std::vector<Segment> GenerateRandomShortSegments(int count, const Bounds& bounds,
                                                 double maxLength, unsigned seed);

}

#endif
