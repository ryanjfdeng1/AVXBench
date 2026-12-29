# AVXBench

Cross-platform Audio AI Inference Benchmark & Optimization.

AVXBench is a C++17 benchmark harness for audio AI inference. Stage 1 integrates [whisper.cpp](https://github.com/ggml-org/whisper.cpp) and establishes a reproducible tiny/base CPU/Metal baseline on Apple Silicon.

## Current status

- [x] C++17 CLI and CMake scaffold
- [x] whisper.cpp C API integration via CMake FetchContent (pinned to v1.9.6)
- [x] CPU and Metal backend selection
- [x] WAV input validation (16 kHz, mono, PCM16)
- [x] CSV and JSONL result recording
- [x] Mean, median, min, max, P95, standard deviation, and coefficient of variation metrics
- [ ] Verify dependency build and benchmark execution on target Mac
- [ ] Add peak-memory sampling and environment metadata

## Build

Requirements: CMake 3.20+, Git, and a C++17 compiler. On macOS, install Xcode Command Line Tools; Ninja is recommended.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

On Apple platforms, the build enables ggml Metal support. CPU runs disable GPU use; Metal runs request GPU use. Confirm Metal availability in runtime output before treating a result as a Metal measurement.

## Download models and test audio

```bash
bash scripts/download_models.sh
bash scripts/download_sample.sh
```

This downloads the tiny/base ggml models and the upstream JFK WAV sample. Large model and audio files are not stored in Git.

## Run all four combinations

```bash
./build/avxbench --model both --backend both --audio samples/jfk.wav --threads 4 --warmup 1 --repeats 3
```

Results are appended to `results/benchmarks.csv` and `results/benchmarks.jsonl`. JSONL records use schema version 2 and retain the existing fields while adding median, sample standard deviation, and coefficient of variation (CV). P95 uses the nearest-rank method; with 10 measured runs it equals the maximum, so use 30+ repetitions for more stable comparisons and preferably 100+ when P95 is a key metric.

See [docs/stage-1.md](docs/stage-1.md) for setup, methodology, supported audio format, and troubleshooting. See [docs/roadmap.md](docs/roadmap.md) for future work.

RTF = inference time in seconds / input audio duration in seconds. RTF below 1.0 means faster than real-time.
