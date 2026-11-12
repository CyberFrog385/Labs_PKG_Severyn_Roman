#include "core/SpatialIndex.h"

#include <algorithm>

namespace clip {

namespace {

const int kLeft = 1;
const int kRight = 2;
const int kBottom = 4;
const int kTop = 8;

Bounds IntersectBounds(const Bounds& a, const Bounds& b) {
    return Bounds(std::max(a.xmin, b.xmin), std::max(a.ymin, b.ymin),
                  std::min(a.xmax, b.xmax), std::min(a.ymax, b.ymax));
}

bool ValidBounds(const Bounds& bounds) {
    return bounds.xmax >= bounds.xmin && bounds.ymax >= bounds.ymin;
}

bool BoundsInside(const Bounds& inner, const Bounds& outer) {
    return inner.xmin >= outer.xmin - kEpsilon &&
           inner.xmax <= outer.xmax + kEpsilon &&
           inner.ymin >= outer.ymin - kEpsilon &&
           inner.ymax <= outer.ymax + kEpsilon;
}

}

SpatialIndex::Node::Node() : bounds(), items() {
    children[0] = -1;
    children[1] = -1;
    children[2] = -1;
    children[3] = -1;
}

int ComputeBoxMask(const Bounds& bounds, const Rect& window) {
    int mask = 0;
    if (bounds.xmax < window.xmin - kEpsilon) {
        mask |= kLeft;
    } else if (bounds.xmin > window.xmax + kEpsilon) {
        mask |= kRight;
    }
    if (bounds.ymax < window.ymin - kEpsilon) {
        mask |= kBottom;
    } else if (bounds.ymin > window.ymax + kEpsilon) {
        mask |= kTop;
    }
    return mask;
}

bool AabbReject(const Segment& segment, const Rect& window) {
    const Bounds bounds = SegmentBounds(segment, 0.0);
    return ComputeBoxMask(bounds, window) != 0;
}

SpatialIndex::SpatialIndex()
    : segments_(), nodes_(), rootBounds_(), maxDepthReached_(0), bucketSize_(16) {
}

void SpatialIndex::Build(const std::vector<Segment>& segments, const Bounds& bounds,
                         int maxDepth, int bucketSize) {
    segments_ = segments;
    nodes_.clear();
    rootBounds_ = NormalizedBounds(bounds);
    maxDepthReached_ = 0;
    bucketSize_ = bucketSize > 0 ? bucketSize : 16;

    if (segments_.empty()) {
        return;
    }

    if (rootBounds_.xmax <= rootBounds_.xmin + kEpsilon ||
        rootBounds_.ymax <= rootBounds_.ymin + kEpsilon) {
        rootBounds_.xmin -= 1.0;
        rootBounds_.xmax += 1.0;
        rootBounds_.ymin -= 1.0;
        rootBounds_.ymax += 1.0;
    }

    std::vector<int> items;
    items.reserve(segments_.size());
    for (std::size_t i = 0; i < segments_.size(); ++i) {
        items.push_back(static_cast<int>(i));
    }

    nodes_.reserve(segments_.size() / 4 + 16);
    BuildNode(items, rootBounds_, 0, maxDepth > 0 ? maxDepth : 8, bucketSize_);
}

void SpatialIndex::Clear() {
    segments_.clear();
    nodes_.clear();
    rootBounds_ = Bounds();
    maxDepthReached_ = 0;
}

int SpatialIndex::BuildNode(const std::vector<int>& items, const Bounds& bounds,
                            int depth, int maxDepth, int bucketSize) {
    const int index = static_cast<int>(nodes_.size());
    nodes_.push_back(Node());
    nodes_[static_cast<std::size_t>(index)].bounds = bounds;
    if (depth > maxDepthReached_) {
        maxDepthReached_ = depth;
    }

    if (items.size() <= static_cast<std::size_t>(bucketSize) ||
        depth >= maxDepth) {
        nodes_[static_cast<std::size_t>(index)].items = items;
        return index;
    }

    const double midX = (bounds.xmin + bounds.xmax) * 0.5;
    const double midY = (bounds.ymin + bounds.ymax) * 0.5;
    const Bounds childBounds[4] = {
        Bounds(bounds.xmin, bounds.ymin, midX, midY),
        Bounds(midX, bounds.ymin, bounds.xmax, midY),
        Bounds(bounds.xmin, midY, midX, bounds.ymax),
        Bounds(midX, midY, bounds.xmax, bounds.ymax)
    };

    std::vector<int> nodeItems;
    std::vector<int> childItems[4];
    for (std::size_t i = 0; i < items.size(); ++i) {
        const Segment& segment = segments_[static_cast<std::size_t>(items[i])];
        const Bounds segmentBounds = SegmentBounds(segment, 0.0);
        int owner = -1;
        int overlapCount = 0;
        for (int child = 0; child < 4; ++child) {
            if (BoundsOverlap(segmentBounds, childBounds[child])) {
                ++overlapCount;
                owner = child;
            }
        }
        if (overlapCount == 1 && owner >= 0 &&
            BoundsInside(segmentBounds, childBounds[owner])) {
            childItems[owner].push_back(items[i]);
        } else {
            nodeItems.push_back(items[i]);
        }
    }

    bool hasChildren = false;
    for (int child = 0; child < 4; ++child) {
        if (!childItems[child].empty()) {
            hasChildren = true;
            break;
        }
    }

    nodes_[static_cast<std::size_t>(index)].items = nodeItems;
    if (!hasChildren) {
        return index;
    }

    for (int child = 0; child < 4; ++child) {
        if (childItems[child].empty()) {
            continue;
        }
        if (!ValidBounds(IntersectBounds(bounds, childBounds[child]))) {
            continue;
        }
        const int childIndex = BuildNode(childItems[child], childBounds[child],
                                         depth + 1, maxDepth, bucketSize);
        nodes_[static_cast<std::size_t>(index)].children[child] = childIndex;
    }
    return index;
}

void SpatialIndex::Query(const Rect& window, std::vector<int>& indices) const {
    indices.clear();
    const Rect normalized = NormalizedRect(window);
    const Bounds bounds = Bounds(normalized.xmin - kEpsilon, normalized.ymin - kEpsilon,
                                 normalized.xmax + kEpsilon, normalized.ymax + kEpsilon);
    QueryBounds(bounds, indices);
}

void SpatialIndex::QueryBounds(const Bounds& bounds, std::vector<int>& indices) const {
    indices.clear();
    if (nodes_.empty()) {
        return;
    }
    const Bounds normalized = NormalizedBounds(bounds);
    QueryNode(0, normalized, indices);
    std::sort(indices.begin(), indices.end());
    indices.erase(std::unique(indices.begin(), indices.end()), indices.end());
}

void SpatialIndex::QueryNode(int nodeIndex, const Bounds& window,
                             std::vector<int>& indices) const {
    if (nodeIndex < 0) {
        return;
    }
    const Node& node = nodes_[static_cast<std::size_t>(nodeIndex)];
    if (!BoundsOverlap(node.bounds, window)) {
        return;
    }
    for (std::size_t i = 0; i < node.items.size(); ++i) {
        const int segmentIndex = node.items[i];
        const Segment& segment = segments_[static_cast<std::size_t>(segmentIndex)];
        if (BoundsOverlap(SegmentBounds(segment, 0.0), window)) {
            indices.push_back(segmentIndex);
        }
    }
    for (int child = 0; child < 4; ++child) {
        QueryNode(node.children[child], window, indices);
    }
}

bool SpatialIndex::Empty() const {
    return nodes_.empty();
}

int SpatialIndex::Depth() const {
    return maxDepthReached_;
}

std::size_t SpatialIndex::NodeCount() const {
    return nodes_.size();
}

std::size_t SpatialIndex::SegmentCount() const {
    return segments_.size();
}

const std::vector<Segment>& SpatialIndex::Segments() const {
    return segments_;
}

const Bounds& SpatialIndex::RootBounds() const {
    return rootBounds_;
}

}
