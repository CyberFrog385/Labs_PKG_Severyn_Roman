#ifndef LABA4_BENCHMARK_H
#define LABA4_BENCHMARK_H

#include <functional>
#include <string>
#include <vector>

struct BenchmarkResult {
    std::string kind;
    std::string algorithm;
    int count;
    int length;
    double milliseconds;
    double microsecondsPerPrimitive;
};

class Benchmark {
public:
    typedef std::function<void(int)> ProgressCallback;

    static std::vector<BenchmarkResult> RunStandard(bool quick = false,
                                                    ProgressCallback progress = ProgressCallback());
    static bool WriteCsv(const std::string& path, const std::vector<BenchmarkResult>& results);
    static bool SelfCheck(std::string& report);
    static bool ExportExamples(const std::string& directory);
};

#endif
