# AVXBench

Cross-platform Audio AI Inference Benchmark & Optimization.

AVXBench is a C++17 project for measuring and improving audio AI inference performance across CPU and accelerator backends. The first target is reproducible benchmarking of whisper.cpp on Apple Silicon (CPU and Metal).

## Project status

**Stage 0 — project scaffold.** The current executable is a synthetic smoke benchmark. Whisper model loading and inference are not integrated yet.

## Goals

- Establish a reproducible benchmark harness.
- Measure model loading time, inference latency, real-time factor (RTF), latency distribution, and peak memory where available.
- Compare CPU and accelerator backends under controlled conditions.
- Explore threading, SIMD, memory use, and backend-specific optimization.
- Keep the core benchmark and result format extensible to CUDA and other accelerators.

## Build

Requirements: CMake 3.20+, a C++17 compiler, and optionally Ninja.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/avxbench --help
./build/avxbench --iterations 1000000 --warmup 2
```

## Benchmark discipline

For comparable results, record the hardware, OS, compiler, build type, backend, model, audio sample, decoding parameters, thread count, warmup count, and iteration count. Do not compare runs with different configurations as if they were equivalent.

RTF is defined as:

```
RTF = inference_time_seconds / audio_duration_seconds
```

An RTF below 1.0 means inference completed faster than the audio duration.

## Repository layout

- `include/avxbench/` — public headers
- `src/` — benchmark executable and implementation
- `benchmarks/` — benchmark configurations
- `docs/` — roadmap and result schema
- `results/` — reserved for benchmark output (large result files are ignored)

## Roadmap

See [docs/roadmap.md](docs/roadmap.md).

## License

TBD. Add a license before accepting external contributions.
