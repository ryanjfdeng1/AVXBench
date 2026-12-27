#include "avxbench/benchmark.hpp"

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <vector>

namespace avxbench {
namespace {

double run_once(std::size_t iterations) {
    // A small deterministic workload to verify the harness, not an AI benchmark.
    std::vector<std::uint64_t> values(1024, 1);
    volatile std::uint64_t checksum = 0;
    const auto start = std::chrono::steady_clock::now();

    for (std::size_t i = 0; i < iterations; ++i) {
        auto& value = values[i % values.size()];
        value = value * 1664525ULL + 1013904223ULL;
        checksum = checksum + value;
    }

    const auto end = std::chrono::steady_clock::now();
    (void)checksum;
    return std::chrono::duration<double, std::milli>(end - start).count();
}

}  // namespace

BenchmarkResult run_smoke_benchmark(const BenchmarkConfig& config) {
    for (std::size_t i = 0; i < config.warmup; ++i) {
        (void)run_once(config.iterations);
    }

    const double elapsed_ms = run_once(config.iterations);
    const double elapsed_seconds = elapsed_ms / 1000.0;

    BenchmarkResult result;
    result.elapsed_ms = elapsed_ms;
    result.iterations = config.iterations;
    result.operations_per_second =
        elapsed_seconds > 0.0
            ? static_cast<double>(config.iterations) / elapsed_seconds
            : 0.0;
    return result;
}

std::string format_result(const BenchmarkResult& result) {
    std::ostringstream output;
    output << std::fixed << std::setprecision(3)
           << "Smoke benchmark (synthetic workload)\n"
           << "Iterations: " << result.iterations << "\n"
           << "Elapsed: " << result.elapsed_ms << " ms\n"
           << std::setprecision(1)
           << "Throughput: " << result.operations_per_second
           << " operations/s\n";
    return output.str();
}

}  // namespace avxbench
