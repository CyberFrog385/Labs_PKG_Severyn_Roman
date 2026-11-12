#ifndef CLIPPING_SPATIALINDEX_H
#define CLIPPING_SPATIALINDEX_H

#include <vector>

#include "core/Geometry.h"

namespace clip {

int ComputeBoxMask(const Bounds& bounds, const Rect& window);
bool AabbReject(const Segment& segment, const Rect& window);

class SpatialIndex {
public:
    SpatialIndex();

    void Build(const std::vector<Segment>& segments, const Bounds& bounds,
               int maxDepth, int bucketSize);
    void Clear();
    void Query(const Rect& window, std::vector<int>& indices) const;
    void QueryBounds(const Bounds& bounds, std::vector<int>& indices) const;

    bool Empty() const;
    int Depth() const;
    std::size_t NodeCount() const;
    std::size_t SegmentCount() const;
    const std::vector<Segment>& Segments() const;
    const Bounds& RootBounds() const;

private:
    struct Node {
        Bounds bounds;
        std::vector<int> items;
        int children[4];

        Node();
    };

    int BuildNode(const std::vector<int>& items, const Bounds& bounds,
                  int depth, int maxDepth, int bucketSize);
    void QueryNode(int nodeIndex, const Bounds& window,
                   std::vector<int>& indices) const;

    std::vector<Segment> segments_;
    std::vector<Node> nodes_;
    Bounds rootBounds_;
    int maxDepthReached_;
    int bucketSize_;
};

}

#endif
