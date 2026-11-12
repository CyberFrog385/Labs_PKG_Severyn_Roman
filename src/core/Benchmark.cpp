#include "core/Benchmark.h"

#include <chrono>

namespace clip {

namespace {

typedef std::chrono::high_resolution_clock Clock;

double ElapsedMilliseconds(const Clock::time_point& start,
                           const Clock::time_point& finish) {
    return std::chrono::duration<double, std::milli>(finish - start).count();
}

std::size_t DirectQuery(const std::vector<Segment>& segments,
                        const std::vector<Rect>& queries) {
    std::size_t count = 0;
    for (std::size_t q = 0; q < queries.size(); ++q) {
        for (std::size_t i = 0; i < segments.size(); ++i) {
            if (!AabbReject(segments[i], queries[q])) {
                ++count;
            }
        }
    }
    return count;
}

}

LineBenchmarkRow::LineBenchmarkRow()
    : algorithm(LINE_SUTHERLAND_COHEN), multiplications(0), divisions(0),
      visibleCount(0), milliseconds(0.0) {
}

TreeBenchmarkRow::TreeBenchmarkRow()
    : depth(0), bucketSize(0), nodeCount(0), matchCount(0),
      buildMilliseconds(0.0), directMilliseconds(0.0),
      indexedMilliseconds(0.0), averageIndexedMilliseconds(0.0),
      speedup(0.0) {
}

std::vector<LineBenchmarkRow> Benchmark::RunLineBenchmark(
    const std::vector<Segment>& segments, const Rect& window) {
    std::vector<LineBenchmarkRow> rows;
    const LineClipAlgorithm algorithms[3] = {
        LINE_SUTHERLAND_COHEN,
        LINE_LIANG_BARSKY,
        LINE_MIDPOINT
    };

    for (int algorithmIndex = 0; algorithmIndex < 3; ++algorithmIndex) {
        LineBenchmarkRow row;
        row.algorithm = algorithms[algorithmIndex];
        const Clock::time_point start = Clock::now();
        for (std::size_t i = 0; i < segments.size(); ++i) {
            const LineClipResult result = LineClipper::Clip(
                segments[i], window, row.algorithm);
            row.multiplications += result.stats.multiplications;
            row.divisions += result.stats.divisions;
            if (result.visible) {
                ++row.visibleCount;
            }
        }
        const Clock::time_point finish = Clock::now();
        row.milliseconds = ElapsedMilliseconds(start, finish);
        rows.push_back(row);
    }
    return rows;
}

std::vector<TreeBenchmarkRow> Benchmark::RunTreeBenchmark(
    const std::vector<Segment>& segments, const Bounds& bounds,
    const std::vector<Rect>& queries, const std::vector<int>& depths,
    int bucketSize, int repeats) {
    std::vector<TreeBenchmarkRow> rows;
    if (queries.empty() || repeats <= 0) {
        return rows;
    }

    const int actualRepeats = repeats > 0 ? repeats : 1;
    std::size_t directChecksum = 0;
    double directTotal = 0.0;

    for (int repeat = 0; repeat < actualRepeats; ++repeat) {
        const Clock::time_point start = Clock::now();
        directChecksum += DirectQuery(segments, queries);
        const Clock::time_point finish = Clock::now();
        directTotal += ElapsedMilliseconds(start, finish);
    }

    for (std::size_t depthIndex = 0; depthIndex < depths.size(); ++depthIndex) {
        TreeBenchmarkRow row;
        row.depth = depths[depthIndex];
        row.bucketSize = bucketSize;

        SpatialIndex index;
        const Clock::time_point buildStart = Clock::now();
        index.Build(segments, bounds, row.depth, bucketSize);
        const Clock::time_point buildFinish = Clock::now();
        row.nodeCount = index.NodeCount();
        row.buildMilliseconds = ElapsedMilliseconds(buildStart, buildFinish);

        std::vector<int> indices;
        std::size_t indexedChecksum = 0;
        double indexedTotal = 0.0;
        for (int repeat = 0; repeat < actualRepeats; ++repeat) {
            const Clock::time_point start = Clock::now();
            for (std::size_t q = 0; q < queries.size(); ++q) {
                index.Query(queries[q], indices);
                indexedChecksum += indices.size();
            }
            const Clock::time_point finish = Clock::now();
            indexedTotal += ElapsedMilliseconds(start, finish);
        }

        row.matchCount = indexedChecksum;
        row.directMilliseconds = directTotal / static_cast<double>(actualRepeats);
        row.indexedMilliseconds = indexedTotal / static_cast<double>(actualRepeats);
        row.averageIndexedMilliseconds =
            row.indexedMilliseconds / static_cast<double>(queries.size());
        row.speedup = row.indexedMilliseconds > 1e-12
            ? row.directMilliseconds / row.indexedMilliseconds
            : 0.0;

        if (indexedChecksum == 0 && directChecksum == 0) {
            row.matchCount = 0;
        }
        rows.push_back(row);
    }
    return rows;
}

}
