# AVXBench Roadmap

## Stage 0 — scaffold
- [x] C++17 command-line executable
- [x] CMake build
- [x] Synthetic smoke benchmark to validate the harness
- [ ] Verify build on the target Mac

## Stage 1 — whisper.cpp baseline
- Pin a whisper.cpp version or commit.
- Add an optional dependency integration (documented build path first).
- Benchmark tiny and base models on CPU.
- Record model load time, transcription time, audio duration, RTF, and peak memory where available.
- Add repeat runs and summary statistics.

## Stage 2 — Apple Silicon
- Add and verify the Metal backend.
- Compare CPU and Metal with identical model, audio, and decoding parameters.
- Record hardware/software environment and thread count.

## Stage 3 — profiling and optimization
- Profile hot paths and memory allocations.
- Explore thread scheduling, SIMD, batching, and memory layout.
- Require correctness checks alongside every performance comparison.

## Stage 4 — portability
- Add backend adapters and documented build presets.
- Explore CUDA and other accelerator backends when suitable hardware and SDKs are available.
