#include "core/PolygonClipper.h"

#include <algorithm>
#include <cmath>

namespace clip {

namespace {

struct Crossing {
    Point point;
    int subjectEdge;
    double subjectT;
    int clipEdge;
    double clipT;
    int id;
    bool subjectEntry;
    bool clipEntry;
};

struct Node {
    Point point;
    bool intersection;
    bool entry;
    bool visited;
    int crossingId;
    int neighbor;

    Node()
        : point(), intersection(false), entry(false), visited(false),
          crossingId(-1), neighbor(-1) {
    }
};

struct EdgeCrossing {
    int edge;
    double parameter;
    int crossingIndex;
};

bool EdgeCrossingLess(const EdgeCrossing& a, const EdgeCrossing& b) {
    if (a.edge != b.edge) {
        return a.edge < b.edge;
    }
    return a.parameter < b.parameter;
}

std::vector<Point> WindowVertices(const Rect& window) {
    std::vector<Point> points;
    points.push_back(Point(window.xmin, window.ymin));
    points.push_back(Point(window.xmax, window.ymin));
    points.push_back(Point(window.xmax, window.ymax));
    points.push_back(Point(window.xmin, window.ymax));
    return points;
}

int NextIndex(int index, int size) {
    return (index + 1) % size;
}

void BuildNodes(const std::vector<Point>& polygon,
                const std::vector<Point>& otherPolygon,
                int crossingEdgeIndex,
                const std::vector<Crossing>& crossings,
                const Rect& window,
                bool useWindowInside,
                std::vector<Node>& nodes,
                std::vector<int>& nodeByCrossing) {
    nodes.clear();
    nodeByCrossing.assign(crossings.size(), -1);

    std::vector<std::vector<EdgeCrossing> > byEdge(polygon.size());
    for (std::size_t i = 0; i < crossings.size(); ++i) {
        EdgeCrossing item;
        item.edge = crossingEdgeIndex == 0 ? crossings[i].subjectEdge : crossings[i].clipEdge;
        item.parameter = crossingEdgeIndex == 0 ? crossings[i].subjectT : crossings[i].clipT;
        item.crossingIndex = static_cast<int>(i);
        byEdge[static_cast<std::size_t>(item.edge)].push_back(item);
    }

    for (std::size_t i = 0; i < polygon.size(); ++i) {
        Node vertex;
        vertex.point = polygon[i];
        nodes.push_back(vertex);

        std::vector<EdgeCrossing>& list = byEdge[i];
        std::sort(list.begin(), list.end(), EdgeCrossingLess);

        bool inside = useWindowInside
            ? RectContains(window, polygon[i])
            : PointInPolygon(polygon[i], otherPolygon);

        for (std::size_t k = 0; k < list.size(); ++k) {
            const Crossing& crossing = crossings[static_cast<std::size_t>(list[k].crossingIndex)];
            Node node;
            node.point = crossing.point;
            node.intersection = true;
            node.entry = !inside;
            node.crossingId = crossing.id;
            nodes.push_back(node);
            inside = !inside;
        }
    }
}

void RemoveDuplicateNodes(std::vector<Node>& nodes) {
    if (nodes.empty()) {
        return;
    }
    std::vector<Node> result;
    result.reserve(nodes.size());
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        if (!result.empty() && NearlyEqualPoint(result.back().point, nodes[i].point)) {
            if (!result.back().intersection && nodes[i].intersection) {
                result.back() = nodes[i];
            }
            continue;
        }
        result.push_back(nodes[i]);
    }
    if (result.size() > 1 && NearlyEqualPoint(result.back().point, result.front().point)) {
        if (!result.front().intersection && result.back().intersection) {
            result.front() = result.back();
        }
        result.pop_back();
    }
    nodes.swap(result);
}

bool PointInsideExpandedWindow(const Rect& window, const Point& point) {
    return RectContains(window, point);
}


struct SplitVertex {
    double parameter;
    Point point;
};

bool SplitVertexLess(const SplitVertex& a, const SplitVertex& b) {
    return a.parameter < b.parameter;
}

void AppendUniquePoint(std::vector<Point>& points, const Point& point) {
    if (points.empty() || !NearlyEqualPoint(points.back(), point)) {
        points.push_back(point);
    }
}

std::vector<std::vector<Point> > SplitContour(const std::vector<Point>& polygon) {
    std::vector<std::vector<Point> > result;
    const std::size_t count = polygon.size();
    if (count < 3) {
        return result;
    }

    std::vector<std::vector<SplitVertex> > cuts(count);
    for (std::size_t i = 0; i < count; ++i) {
        const Point& a = polygon[i];
        const Point& b = polygon[(i + 1) % count];
        for (std::size_t j = i + 1; j < count; ++j) {
            const bool adjacent =
                j == (i + 1) % count || i == (j + 1) % count;
            if (adjacent) {
                continue;
            }
            const Point& c = polygon[j];
            const Point& d = polygon[(j + 1) % count];
            Point hit;
            double t = 0.0;
            double u = 0.0;
            if (!SegmentIntersection(a, b, c, d, hit, t, u)) {
                continue;
            }
            if (t > 1e-9 && t < 1.0 - 1e-9) {
                SplitVertex item;
                item.parameter = t;
                item.point = hit;
                cuts[i].push_back(item);
            }
            if (u > 1e-9 && u < 1.0 - 1e-9) {
                SplitVertex item;
                item.parameter = u;
                item.point = hit;
                cuts[j].push_back(item);
            }
        }
    }

    std::vector<Point> walk;
    for (std::size_t i = 0; i < count; ++i) {
        AppendUniquePoint(walk, polygon[i]);
        std::vector<SplitVertex>& edgeCuts = cuts[i];
        std::sort(edgeCuts.begin(), edgeCuts.end(), SplitVertexLess);
        for (std::size_t k = 0; k < edgeCuts.size(); ++k) {
            AppendUniquePoint(walk, edgeCuts[k].point);
        }
    }
    AppendUniquePoint(walk, polygon[0]);

    std::vector<Point> path;
    for (std::size_t i = 0; i < walk.size(); ++i) {
        const Point& point = walk[i];
        int found = -1;
        for (std::size_t k = 0; k < path.size(); ++k) {
            if (NearlyEqualPoint(path[k], point)) {
                found = static_cast<int>(k);
                break;
            }
        }
        if (found < 0) {
            path.push_back(point);
            continue;
        }
        if (found == static_cast<int>(path.size()) - 1) {
            continue;
        }

        std::vector<Point> loop;
        for (std::size_t k = static_cast<std::size_t>(found); k < path.size(); ++k) {
            AppendUniquePoint(loop, path[k]);
        }
        if (loop.size() >= 3) {
            result.push_back(loop);
        }
        path.resize(static_cast<std::size_t>(found) + 1);
    }

    if (path.size() >= 3) {
        result.push_back(path);
    }

    if (result.empty()) {
        result.push_back(polygon);
    }
    return result;
}

std::vector<Contour> ClipSimpleContour(const Contour& contour, const Rect& window) {
    std::vector<Contour> result;
    if (contour.points.size() < 3) {
        return result;
    }

    std::vector<Point> subject = contour.points;
    MakeCounterClockwise(subject);
    const Rect expanded = PolygonClipper::ExpandedWindow(window);
    const std::vector<Point> clipPolygon = WindowVertices(expanded);

    std::vector<Crossing> crossings;
    for (std::size_t i = 0; i < subject.size(); ++i) {
        const Point& a = subject[i];
        const Point& b = subject[(i + 1) % subject.size()];
        for (int j = 0; j < 4; ++j) {
            const Point& c = clipPolygon[static_cast<std::size_t>(j)];
            const Point& d = clipPolygon[static_cast<std::size_t>((j + 1) % 4)];
            Point hit;
            double ts = 0.0;
            double tc = 0.0;
            if (!SegmentIntersection(a, b, c, d, hit, ts, tc)) {
                continue;
            }
            if (ts <= 1e-9 || ts >= 1.0 - 1e-9 ||
                tc <= 1e-9 || tc >= 1.0 - 1e-9) {
                continue;
            }
            Crossing crossing;
            crossing.point = hit;
            crossing.subjectEdge = static_cast<int>(i);
            crossing.subjectT = ts;
            crossing.clipEdge = j;
            crossing.clipT = tc;
            crossing.id = static_cast<int>(crossings.size());
            crossing.subjectEntry = false;
            crossing.clipEntry = false;
            crossings.push_back(crossing);
        }
    }

    std::vector<Crossing> uniqueCrossings;
    for (std::size_t i = 0; i < crossings.size(); ++i) {
        bool duplicate = false;
        for (std::size_t k = 0; k < uniqueCrossings.size(); ++k) {
            if (crossings[i].subjectEdge == uniqueCrossings[k].subjectEdge &&
                std::fabs(crossings[i].subjectT - uniqueCrossings[k].subjectT) <= 1e-9) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            Crossing item = crossings[i];
            item.id = static_cast<int>(uniqueCrossings.size());
            uniqueCrossings.push_back(item);
        }
    }
    crossings.swap(uniqueCrossings);

    if (crossings.empty()) {
        if (PointInsideExpandedWindow(expanded, subject[0])) {
            Contour inside;
            inside.points = contour.points;
            inside.hole = contour.hole;
            result.push_back(inside);
        } else if (PointInPolygon(clipPolygon[0], subject)) {
            Contour inside;
            inside.points = clipPolygon;
            inside.hole = contour.hole;
            result.push_back(inside);
        }
        return result;
    }

    std::vector<Node> subjectNodes;
    std::vector<Node> clipNodes;
    std::vector<int> subjectByCrossing;
    std::vector<int> clipByCrossing;

    BuildNodes(subject, clipPolygon, 0, crossings, expanded, true,
               subjectNodes, subjectByCrossing);
    BuildNodes(clipPolygon, subject, 1, crossings, expanded, false,
               clipNodes, clipByCrossing);

    RemoveDuplicateNodes(subjectNodes);
    RemoveDuplicateNodes(clipNodes);

    subjectByCrossing.assign(crossings.size(), -1);
    clipByCrossing.assign(crossings.size(), -1);

    for (std::size_t i = 0; i < subjectNodes.size(); ++i) {
        if (subjectNodes[i].crossingId >= 0) {
            subjectByCrossing[static_cast<std::size_t>(subjectNodes[i].crossingId)] =
                static_cast<int>(i);
        }
    }
    for (std::size_t i = 0; i < clipNodes.size(); ++i) {
        if (clipNodes[i].crossingId >= 0) {
            clipByCrossing[static_cast<std::size_t>(clipNodes[i].crossingId)] =
                static_cast<int>(i);
        }
    }

    for (std::size_t i = 0; i < crossings.size(); ++i) {
        const int subjectIndex = subjectByCrossing[i];
        const int clipIndex = clipByCrossing[i];
        if (subjectIndex < 0 || clipIndex < 0) {
            continue;
        }
        subjectNodes[static_cast<std::size_t>(subjectIndex)].neighbor = clipIndex;
        clipNodes[static_cast<std::size_t>(clipIndex)].neighbor = subjectIndex;
    }

    if (subjectNodes.empty() || clipNodes.empty()) {
        return result;
    }

    for (std::size_t start = 0; start < subjectNodes.size(); ++start) {
        if (!subjectNodes[start].intersection || !subjectNodes[start].entry ||
            subjectNodes[start].visited) {
            continue;
        }

        Contour clipped;
        clipped.hole = contour.hole;
        int current = static_cast<int>(start);
        bool onSubject = true;
        bool first = true;
        int guard = 0;

        while (guard++ < 20000) {
            if (!first && onSubject && current == static_cast<int>(start)) {
                break;
            }

            Node& node = onSubject
                ? subjectNodes[static_cast<std::size_t>(current)]
                : clipNodes[static_cast<std::size_t>(current)];

            if (!first && node.visited && node.intersection) {
                break;
            }

            if (first || !NearlyEqualPoint(clipped.points.empty() ? node.point : clipped.points.back(),
                                           node.point)) {
                clipped.points.push_back(node.point);
            }
            first = false;

            if (onSubject) {
                if (node.intersection && !node.entry) {
                    node.visited = true;
                    const int neighbor = node.neighbor;
                    if (neighbor < 0) {
                        break;
                    }
                    clipNodes[static_cast<std::size_t>(neighbor)].visited = true;
                    current = NextIndex(neighbor, static_cast<int>(clipNodes.size()));
                    onSubject = false;
                } else {
                    if (node.intersection) {
                        node.visited = true;
                    }
                    current = NextIndex(current, static_cast<int>(subjectNodes.size()));
                }
            } else {
                if (node.intersection && !node.entry) {
                    node.visited = true;
                    const int neighbor = node.neighbor;
                    if (neighbor < 0) {
                        break;
                    }
                    subjectNodes[static_cast<std::size_t>(neighbor)].visited = true;
                    if (neighbor == static_cast<int>(start)) {
                        break;
                    }
                    current = NextIndex(neighbor, static_cast<int>(subjectNodes.size()));
                    onSubject = true;
                } else {
                    if (node.intersection) {
                        node.visited = true;
                    }
                    current = NextIndex(current, static_cast<int>(clipNodes.size()));
                }
            }
        }

        if (clipped.points.size() > 1 &&
            NearlyEqualPoint(clipped.points.front(), clipped.points.back())) {
            clipped.points.pop_back();
        }
        if (clipped.points.size() >= 3) {
            result.push_back(clipped);
        }
    }

    if (result.empty()) {
        if (PointInsideExpandedWindow(expanded, subject[0])) {
            Contour inside;
            inside.points = contour.points;
            inside.hole = contour.hole;
            result.push_back(inside);
        } else if (PointInPolygon(clipPolygon[0], subject)) {
            Contour inside;
            inside.points = clipPolygon;
            inside.hole = contour.hole;
            result.push_back(inside);
        }
    }

    return result;
}

}

Rect PolygonClipper::ExpandedWindow(const Rect& window) {
    const double delta = kEpsilon * 0.5;
    return Rect(window.xmin - delta, window.ymin - delta,
                window.xmax + delta, window.ymax + delta);
}

std::vector<Contour> PolygonClipper::ClipContour(const Contour& contour,
                                                 const Rect& window) {
    std::vector<Contour> result;
    const std::vector<std::vector<Point> > loops = SplitContour(contour.points);
    for (std::size_t i = 0; i < loops.size(); ++i) {
        Contour part;
        part.points = loops[i];
        part.hole = contour.hole;
        const std::vector<Contour> clipped = ClipSimpleContour(part, window);
        result.insert(result.end(), clipped.begin(), clipped.end());
    }
    return result;
}

std::vector<Contour> PolygonClipper::Clip(const std::vector<Contour>& contours,
                                          const Rect& window) {
    std::vector<Contour> result;
    for (std::size_t i = 0; i < contours.size(); ++i) {
        const std::vector<Contour> clipped = ClipContour(contours[i], window);
        result.insert(result.end(), clipped.begin(), clipped.end());
    }
    return result;
}

}
