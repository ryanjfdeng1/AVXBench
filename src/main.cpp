#include "avxbench/benchmark.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
struct Options {
    std::string model = "both";
    std::string backend = "both";
    std::string models_dir = "models";
    std::string audio = "samples/jfk.wav";
    std::string output_dir = "results";
    int threads = 4;
    int warmup = 1;
    int repeats = 3;
};

void usage(const char* exe) {
    std::cout << "AVXBench - Whisper inference benchmark\n\n"
              << "Usage: " << exe << " [options]\n\n"
              << "  --model tiny|base|both       Model selection (default: both)\n"
              << "  --backend cpu|metal|both     Backend selection (default: both)\n"
              << "  --models-dir PATH            Model directory (default: models)\n"
              << "  --audio PATH                 16 kHz mono PCM16 WAV (default: samples/jfk.wav)\n"
              << "  --threads N                  Inference threads (default: 4)\n"
              << "  --warmup N                   Warmup runs (default: 1)\n"
              << "  --repeats N                  Measured runs (default: 3)\n"
              << "  --output-dir PATH            Results directory (default: results)\n"
              << "  --help                       Show this help\n";
}

int parse_int(const std::string& value, const std::string& option, bool zero_ok = false) {
    std::size_t used = 0;
    int result = 0;
    try { result = std::stoi(value, &used); }
    catch (...) { throw std::runtime_error("Invalid value for " + option); }
    if (used != value.size() || result < (zero_ok ? 0 : 1))
        throw std::runtime_error("Invalid value for " + option);
    return result;
}

Options parse(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") { usage(argv[0]); std::exit(0); }
        if (i + 1 >= argc) throw std::runtime_error("Missing value for " + arg);
        const std::string value = argv[++i];
        if (arg == "--model") o.model = value;
        else if (arg == "--backend") o.backend = value;
        else if (arg == "--models-dir") o.models_dir = value;
        else if (arg == "--audio") o.audio = value;
        else if (arg == "--output-dir") o.output_dir = value;
        else if (arg == "--threads") o.threads = parse_int(value, arg);
        else if (arg == "--warmup") o.warmup = parse_int(value, arg, true);
        else if (arg == "--repeats") o.repeats = parse_int(value, arg);
        else throw std::runtime_error("Unknown option: " + arg);
    }
    if (o.model != "tiny" && o.model != "base" && o.model != "both")
        throw std::runtime_error("--model must be tiny, base, or both");
    if (o.backend != "cpu" && o.backend != "metal" && o.backend != "both")
        throw std::runtime_error("--backend must be cpu, metal, or both");
    return o;
}
}  // namespace

int main(int argc, char** argv) {
    try {
        const Options options = parse(argc, argv);
        const std::vector<std::string> models = options.model == "both"
            ? std::vector<std::string>{"tiny", "base"} : std::vector<std::string>{options.model};
        const std::vector<avxbench::Backend> backends = options.backend == "both"
            ? std::vector<avxbench::Backend>{avxbench::Backend::Cpu, avxbench::Backend::Metal}
            : std::vector<avxbench::Backend>{options.backend == "cpu"
                ? avxbench::Backend::Cpu : avxbench::Backend::Metal};

        for (const auto& model : models) {
            const auto model_path = std::filesystem::path(options.models_dir) / ("ggml-" + model + ".bin");
            if (!std::filesystem::exists(model_path))
                throw std::runtime_error("Model not found: " + model_path.string() +
                                         ". Run scripts/download_models.sh first.");
            for (const auto backend : backends) {
                avxbench::BenchmarkConfig config;
                config.model_name = model;
                config.model_path = model_path.string();
                config.audio_path = options.audio;
                config.output_dir = options.output_dir;
                config.backend = backend;
                config.threads = options.threads;
                config.warmup = options.warmup;
                config.repeats = options.repeats;

                std::cout << "\n[" << model << " / " << avxbench::backend_name(backend) << "]\n";
                const auto result = avxbench::run_whisper_benchmark(config);
                avxbench::append_result(result, options.output_dir);
                std::cout << "Model load: " << result.model_load_ms << " ms\n"
                          << "Audio duration: " << result.audio_duration_seconds << " s\n"
                          << "Mean inference: " << result.mean_inference_ms << " ms\n"
                          << "Median inference: " << result.median_inference_ms << " ms\n"
                          << "Stddev: " << result.stddev_inference_ms << " ms\n"
                          << "CV: " << result.cv_inference_percent << "%\n"
                          << "P95 inference: " << result.p95_inference_ms << " ms\n"
                          << "RTF: " << result.rtf << "\n";
            }
        }
        std::cout << "\nResults appended to " << options.output_dir
                  << "/benchmarks.csv and benchmarks.jsonl\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "AVXBench error: " << e.what() << '\n';
        return 1;
    }
}
