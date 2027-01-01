#include "avxbench/benchmark.hpp"
#include "avxbench/wav.hpp"

#include "whisper.h"
#include "ggml-backend.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace avxbench {
namespace {
using Clock = std::chrono::steady_clock;

std::string csv_escape(const std::string& value) {
    std::string out = "\"";
    for (char c : value) {
        if (c == '\"') out += "\"\"";
        else out += c;
    }
    return out + "\"";
}

std::string json_escape(const std::string& value) {
    std::string out;
    for (char c : value) {
        if (c == '\\' || c == '\"') out += '\\';
        if (c == '\n') out += "\\n";
        else if (c != '\r') out += c;
    }
    return out;
}

double median(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    const std::size_t middle = values.size() / 2U;
    if (values.size() % 2U == 0U)
        return (values[middle - 1U] + values[middle]) / 2.0;
    return values[middle];
}

double percentile95(std::vector<double> values) {
    // Nearest-rank percentile: for 10 samples P95 is the maximum.
    std::sort(values.begin(), values.end());
    const auto index = static_cast<std::size_t>(std::ceil(0.95 * values.size())) - 1U;
    return values[std::min(index, values.size() - 1U)];
}
}  // namespace

std::string backend_name(Backend backend) {
    return backend == Backend::Cpu ? "cpu" : "metal";
}

BenchmarkResult run_whisper_benchmark(const BenchmarkConfig& config) {
    if (config.threads < 1 || config.repeats < 1 || config.warmup < 0)
        throw std::runtime_error("threads/repeats must be positive and warmup cannot be negative");

    const AudioBuffer audio = load_pcm16_wav(config.audio_path);
    ggml_backend_load_all();
    std::cout << "whisper.cpp system: " << whisper_print_system_info() << std::endl;
    whisper_context_params context_params = whisper_context_default_params();
    context_params.use_gpu = (config.backend == Backend::Metal);

    const auto load_start = Clock::now();
    std::unique_ptr<whisper_context, decltype(&whisper_free)> context(
        whisper_init_from_file_with_params(config.model_path.c_str(), context_params), &whisper_free);
    const auto load_end = Clock::now();
    if (!context) throw std::runtime_error("Failed to load model: " + config.model_path);

    // whisper.cpp may initialize/register the Metal device while loading the context.
    // Query the backend registry only after context initialization has completed.
    // ggml's Metal backend registry is named "MTL" (not "Metal") in
    // whisper.cpp v1.9.6. Device names are exposed separately as MTL0, MTL1, ...
    ggml_backend_reg_t metal_reg = ggml_backend_reg_by_name("MTL");
    std::string metal_device;
    if (metal_reg != nullptr && ggml_backend_reg_dev_count(metal_reg) > 0U) {
        ggml_backend_dev_t device = ggml_backend_reg_dev_get(metal_reg, 0U);
        if (device != nullptr && ggml_backend_dev_name(device) != nullptr)
            metal_device = ggml_backend_dev_name(device);
    }
    const bool metal_available = !metal_device.empty();
    std::cout << "Metal device: " << (metal_available ? metal_device : "not available") << std::endl;
    if (config.backend == Backend::Metal && !metal_available)
        throw std::runtime_error("Metal requested, but no Metal backend device was registered after model initialization");

    whisper_full_params params = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
    params.n_threads = config.threads;
    params.language = "auto";
    params.translate = false;
    params.print_progress = false;
    params.print_realtime = false;
    params.print_timestamps = false;

    const auto infer_once = [&]() {
        const int rc = whisper_full(context.get(), params, audio.samples.data(),
                                    static_cast<int>(audio.samples.size()));
        if (rc != 0) throw std::runtime_error("whisper_full failed with code " + std::to_string(rc));
    };

    for (int i = 0; i < config.warmup; ++i) infer_once();
    std::vector<double> timings;
    timings.reserve(static_cast<std::size_t>(config.repeats));
    for (int i = 0; i < config.repeats; ++i) {
        const auto start = Clock::now();
        infer_once();
        const auto end = Clock::now();
        timings.push_back(std::chrono::duration<double, std::milli>(end - start).count());
    }

    const double total = std::accumulate(timings.begin(), timings.end(), 0.0);
    const double mean = total / static_cast<double>(timings.size());
    double squared_deviation_sum = 0.0;
    for (const double timing : timings) {
        const double deviation = timing - mean;
        squared_deviation_sum += deviation * deviation;
    }
    // Sample standard deviation (Bessel-corrected); zero for a single sample.
    const double stddev = timings.size() > 1U
        ? std::sqrt(squared_deviation_sum / static_cast<double>(timings.size() - 1U))
        : 0.0;
    BenchmarkResult result;
    result.model_name = config.model_name;
    result.backend = backend_name(config.backend);
    result.metal_available = metal_available;
    result.metal_device = metal_device;
    result.backend_verified = (config.backend == Backend::Cpu) || metal_available;
    result.model_path = config.model_path;
    result.audio_path = config.audio_path;
    result.model_load_ms = std::chrono::duration<double, std::milli>(load_end - load_start).count();
    result.audio_duration_seconds = audio.duration_seconds();
    result.mean_inference_ms = mean;
    result.min_inference_ms = *std::min_element(timings.begin(), timings.end());
    result.max_inference_ms = *std::max_element(timings.begin(), timings.end());
    result.median_inference_ms = median(timings);
    result.stddev_inference_ms = stddev;
    result.cv_inference_percent = mean > 0.0 ? (stddev / mean) * 100.0 : 0.0;
    result.p95_inference_ms = percentile95(timings);
    result.rtf = (mean / 1000.0) / result.audio_duration_seconds;
    result.threads = config.threads;
    result.warmup = config.warmup;
    result.repeats = config.repeats;
    return result;
}

void append_result(const BenchmarkResult& r, const std::string& output_dir) {
    namespace fs = std::filesystem;
    fs::create_directories(output_dir);
    const fs::path csv_path = fs::path(output_dir) / "benchmarks.csv";
    const std::string csv_header =
        "model,backend,audio,threads,warmup,repeats,model_load_ms,audio_duration_s,"
        "mean_inference_ms,min_inference_ms,max_inference_ms,p95_inference_ms,"
        "median_inference_ms,stddev_inference_ms,cv_inference_percent,rtf,metal_available,metal_device,backend_verified";
    bool header = !fs::exists(csv_path) || fs::file_size(csv_path) == 0;
    if (!header) {
        std::ifstream existing(csv_path);
        std::string first_line;
        std::getline(existing, first_line);
        if (first_line != csv_header) {
            const fs::path legacy_path = fs::path(output_dir) / "benchmarks_v2.csv";
            if (fs::exists(legacy_path))
                throw std::runtime_error("CSV schema changed and " + legacy_path.string() +
                                         " already exists. Archive the old benchmarks.csv manually, "
                                         "then rerun to create a schema-v2 CSV.");
            fs::rename(csv_path, legacy_path);
            header = true;
            std::cout << "Archived legacy CSV results to " << legacy_path.string() << std::endl;
        }
    }
    std::ofstream csv(csv_path, std::ios::app);
    if (!csv) throw std::runtime_error("Cannot write " + csv_path.string());
    if (header) csv << csv_header << '\n';
    csv << csv_escape(r.model_name) << ',' << csv_escape(r.backend) << ',' << csv_escape(r.audio_path)
        << ',' << r.threads << ',' << r.warmup << ',' << r.repeats
        << ',' << std::fixed << std::setprecision(3) << r.model_load_ms
        << ',' << r.audio_duration_seconds << ',' << r.mean_inference_ms
        << ',' << r.min_inference_ms << ',' << r.max_inference_ms
        << ',' << r.p95_inference_ms << ',' << r.median_inference_ms
        << ',' << r.stddev_inference_ms << ',' << r.cv_inference_percent
        << ',' << r.rtf << ',' << (r.metal_available ? "true" : "false")
        << ',' << csv_escape(r.metal_device) << ',' << (r.backend_verified ? "true" : "false") << '\n';

    const fs::path jsonl_path = fs::path(output_dir) / "benchmarks.jsonl";
    std::ofstream jsonl(jsonl_path, std::ios::app);
    if (!jsonl) throw std::runtime_error("Cannot write " + jsonl_path.string());
    jsonl << std::fixed << std::setprecision(6)
          << "{\"schema_version\":3"
          << ",\"model\":\"" << json_escape(r.model_name) << "\""
          << ",\"backend\":\"" << json_escape(r.backend) << "\""
          << ",\"model_path\":\"" << json_escape(r.model_path) << "\""
          << ",\"audio_path\":\"" << json_escape(r.audio_path) << "\""
          << ",\"threads\":" << r.threads << ",\"warmup\":" << r.warmup
          << ",\"repeats\":" << r.repeats << ",\"model_load_ms\":" << r.model_load_ms
          << ",\"audio_duration_seconds\":" << r.audio_duration_seconds
          << ",\"mean_inference_ms\":" << r.mean_inference_ms
          << ",\"min_inference_ms\":" << r.min_inference_ms
          << ",\"max_inference_ms\":" << r.max_inference_ms
          << ",\"p95_inference_ms\":" << r.p95_inference_ms
          << ",\"median_inference_ms\":" << r.median_inference_ms
          << ",\"stddev_inference_ms\":" << r.stddev_inference_ms
          << ",\"cv_inference_percent\":" << r.cv_inference_percent
          << ",\"rtf\":" << r.rtf
          << ",\"metal_available\":" << (r.metal_available ? "true" : "false")
          << ",\"metal_device\":\"" << json_escape(r.metal_device) << "\""
          << ",\"backend_verified\":" << (r.backend_verified ? "true" : "false") << "}\n";
}
}  // namespace avxbench
