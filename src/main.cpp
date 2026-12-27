#include "avxbench/benchmark.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

namespace {

void print_help(const char* executable) {
    std::cout
        << "AVXBench - Audio AI inference benchmark harness\n\n"
        << "Usage: " << executable << " [options]\n\n"
        << "Options:\n"
        << "  --iterations N  Number of synthetic workload iterations (default: 1000000)\n"
        << "  --warmup N      Number of warmup runs (default: 2)\n"
        << "  --help          Show this help message\n";
}

bool parse_size(const char* text, std::size_t& value) {
    try {
        const auto parsed = std::stoull(text);
        if (parsed == 0) return false;
        value = static_cast<std::size_t>(parsed);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

}  // namespace

int main(int argc, char** argv) {
    avxbench::BenchmarkConfig config;

    for (int i = 1; i < argc; ++i) {
        const std::string arg(argv[i]);
        if (arg == "--help" || arg == "-h") {
            print_help(argv[0]);
            return 0;
        }
        if ((arg == "--iterations" || arg == "--warmup") && i + 1 < argc) {
            std::size_t value = 0;
            if (!parse_size(argv[++i], value)) {
                std::cerr << "Invalid positive integer for " << arg << "\n";
                return 2;
            }
            if (arg == "--iterations") config.iterations = value;
            else config.warmup = value;
            continue;
        }
        std::cerr << "Unknown or incomplete argument: " << arg << "\n";
        print_help(argv[0]);
        return 2;
    }

    const auto result = avxbench::run_smoke_benchmark(config);
    std::cout << avxbench::format_result(result);
    return 0;
}
