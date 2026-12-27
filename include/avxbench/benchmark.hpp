#pragma once

#include <cstddef>
#include <string>

namespace avxbench {

struct BenchmarkConfig {
    std::size_t iterations = 1000000;
    std::size_t warmup = 2;
};

struct BenchmarkResult {
    double elapsed_ms = 0.0;
    double operations_per_second = 0.0;
    std::size_t iterations = 0;
};

BenchmarkResult run_smoke_benchmark(const BenchmarkConfig& config);
std::string format_result(const BenchmarkResult& result);

}  // namespace avxbench
