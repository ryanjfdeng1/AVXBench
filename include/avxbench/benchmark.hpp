#pragma once

#include <cstddef>
#include <string>

namespace avxbench {

enum class Backend { Cpu, Metal };

struct BenchmarkConfig {
    std::string model_name;
    std::string model_path;
    std::string audio_path;
    std::string output_dir = "results";
    Backend backend = Backend::Cpu;
    int threads = 4;
    int warmup = 1;
    int repeats = 3;
};

struct BenchmarkResult {
    std::string model_name;
    std::string backend;
    bool metal_available = false;
    std::string metal_device;
    bool backend_verified = false;
    std::string model_path;
    std::string audio_path;
    double model_load_ms = 0.0;
    double audio_duration_seconds = 0.0;
    double mean_inference_ms = 0.0;
    double min_inference_ms = 0.0;
    double max_inference_ms = 0.0;
    double median_inference_ms = 0.0;
    double stddev_inference_ms = 0.0;
    double cv_inference_percent = 0.0;
    double p95_inference_ms = 0.0;
    double rtf = 0.0;
    int threads = 0;
    int warmup = 0;
    int repeats = 0;
};

BenchmarkResult run_whisper_benchmark(const BenchmarkConfig& config);
void append_result(const BenchmarkResult& result, const std::string& output_dir);
std::string backend_name(Backend backend);

}  // namespace avxbench
