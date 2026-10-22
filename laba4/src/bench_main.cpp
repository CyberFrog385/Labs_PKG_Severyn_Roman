#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "core/Benchmark.h"

namespace {

void PrintUsage() {
    std::cout
        << "Использование: Laba4Bench [опции]\n"
        << "  --benchmark           выполнить полный замер\n"
        << "  --quick               сокращённый замер\n"
        << "  --csv <файл>          сохранить результаты в CSV\n"
        << "  --export <каталог>    сохранить примеры растров в PPM\n"
        << "  --self-check          проверить алгоритмы\n"
        << "  --help                показать эту справку\n";
}

void PrintResults(const std::vector<BenchmarkResult>& results) {
    std::cout << std::left
              << std::setw(16) << "Серия"
              << std::setw(28) << "Алгоритм"
              << std::right
              << std::setw(10) << "N"
              << std::setw(10) << "Параметр"
              << std::setw(14) << "Время, мс"
              << std::setw(16) << "мкс/примитив"
              << "\n";
    std::cout << std::string(94, '-') << "\n";
    std::cout << std::fixed << std::setprecision(4);
    for (std::size_t i = 0; i < results.size(); ++i) {
        std::cout << std::left
                  << std::setw(16) << results[i].kind
                  << std::setw(28) << results[i].algorithm
                  << std::right
                  << std::setw(10) << results[i].count
                  << std::setw(10) << results[i].length
                  << std::setw(14) << results[i].milliseconds
                  << std::setw(16) << results[i].microsecondsPerPrimitive
                  << "\n";
    }
}

}

int main(int argc, char** argv) {
    bool quick = false;
    bool runBenchmark = false;
    bool selfCheck = false;
    std::string csvPath;
    std::string exportDirectory;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--quick") {
            quick = true;
            runBenchmark = true;
        } else if (argument == "--benchmark") {
            runBenchmark = true;
        } else if (argument == "--csv") {
            if (i + 1 >= argc) {
                std::cerr << "Не указан файл для CSV\n";
                return 1;
            }
            csvPath = argv[++i];
            runBenchmark = true;
        } else if (argument == "--export") {
            if (i + 1 >= argc) {
                std::cerr << "Не указан каталог для PPM\n";
                return 1;
            }
            exportDirectory = argv[++i];
        } else if (argument == "--self-check") {
            selfCheck = true;
        } else if (argument == "--help" || argument == "-h") {
            PrintUsage();
            return 0;
        } else {
            std::cerr << "Неизвестная опция: " << argument << "\n";
            PrintUsage();
            return 1;
        }
    }

    if (argc == 1) {
        runBenchmark = true;
    }

    if (selfCheck) {
        std::string report;
        const bool ok = Benchmark::SelfCheck(report);
        std::cout << report;
        if (!ok) {
            return 1;
        }
    }

    if (!exportDirectory.empty()) {
        if (!Benchmark::ExportExamples(exportDirectory)) {
            std::cerr << "Не удалось сохранить PPM в каталог: " << exportDirectory << "\n";
            return 1;
        }
        std::cout << "Примеры растров сохранены: " << exportDirectory << "\n";
    }

    if (runBenchmark) {
        const std::vector<BenchmarkResult> results = Benchmark::RunStandard(quick);
        PrintResults(results);
        if (!csvPath.empty()) {
            if (!Benchmark::WriteCsv(csvPath, results)) {
                std::cerr << "Не удалось записать CSV: " << csvPath << "\n";
                return 1;
            }
            std::cout << "CSV сохранён: " << csvPath << "\n";
        }
    }

    return 0;
}
