# AVXBench Roadmap

## Stage 0 — scaffold
- [x] C++17 command-line executable
- [x] CMake build
- [x] Synthetic smoke benchmark to validate the harness
- [x] Verify initial build on Apple Silicon Mac

## Stage 1 — whisper.cpp baseline
- [x] Pin whisper.cpp release and integrate its C API through CMake FetchContent
- [x] Add tiny/base and CPU/Metal benchmark matrix
- [x] Add PCM16 WAV input validation
- [x] Record load time, inference latency statistics, and RTF to CSV/JSONL
- [ ] Verify dependency build and all four benchmark combinations on target Mac
- [ ] Capture host/compiler/dependency metadata and peak memory

## Stage 2 — Apple Silicon profiling
- [ ] Add reliable Metal runtime/backend verification to each result
- [ ] Compare thread counts and repeated-run stability
- [ ] Profile CPU, Metal, and memory bottlenecks

## Stage 3 — profiling and optimization
- [ ] Profile hot paths and memory allocations
- [ ] Explore thread scheduling, SIMD, batching, and memory layout
- [ ] Require correctness checks alongside every performance comparison

## Stage 4 — portability
- [ ] Add backend adapters and documented build presets
- [ ] Explore CUDA and other accelerator backends when suitable hardware and SDKs are available
