#ifndef CLIPPING_BENCHMARK_H
#define CLIPPING_BENCHMARK_H

#include <string>
#include <vector>

#include "core/ClipAlgorithms.h"
#include "core/Geometry.h"
#include "core/SpatialIndex.h"

namespace clip {

struct LineBenchmarkRow {
    LineClipAlgorithm algorithm;
    long long multiplications;
    long long divisions;
    std::size_t visibleCount;
    double milliseconds;

    LineBenchmarkRow();
};

struct TreeBenchmarkRow {
    int depth;
    int bucketSize;
    std::size_t nodeCount;
    std::size_t matchCount;
    double buildMilliseconds;
    double directMilliseconds;
    double indexedMilliseconds;
    double averageIndexedMilliseconds;
    double speedup;

    TreeBenchmarkRow();
};

class Benchmark {
public:
    static std::vector<LineBenchmarkRow> RunLineBenchmark(
        const std::vector<Segment>& segments, const Rect& window);

    static std::vector<TreeBenchmarkRow> RunTreeBenchmark(
        const std::vector<Segment>& segments, const Bounds& bounds,
        const std::vector<Rect>& queries, const std::vector<int>& depths,
        int bucketSize, int repeats);
};

}

#endif
