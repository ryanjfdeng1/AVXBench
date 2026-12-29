# Stage 1 — whisper.cpp baseline

## Scope

Stage 1 integrates the whisper.cpp C API into AVXBench and runs a 2 × 2 baseline matrix:

| Model | CPU | Metal |
|---|---:|---:|
| tiny | yes | yes |
| base | yes | yes |

whisper.cpp is pinned to release tag `v1.9.6` through CMake FetchContent. On Apple platforms, CMake enables the ggml Metal backend. CPU runs explicitly set `whisper_context_params.use_gpu = false`; Metal runs set it to `true`.

## Requirements

- macOS on Apple Silicon
- Xcode Command Line Tools
- CMake 3.20+
- Git
- Ninja (recommended)

## Configure and build

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The first configure downloads the pinned whisper.cpp source through FetchContent and can take a while. Metal is compiled as part of the dependency on Apple platforms.

## Download models and sample audio

```bash
bash scripts/download_models.sh
bash scripts/download_sample.sh
```

The model files are downloaded from the ggml-org whisper.cpp Hugging Face model repository into `models/`. The sample audio is the public JFK WAV sample from the upstream whisper.cpp repository. Model weights and audio are not committed to AVXBench.

## Run the full matrix

```bash
./build/avxbench \
  --model both \
  --backend both \
  --audio samples/jfk.wav \
  --threads 4 \
  --warmup 1 \
  --repeats 3
```

This runs tiny/CPU, tiny/Metal, base/CPU, and base/Metal. You can run one cell independently, for example:

```bash
./build/avxbench --model tiny --backend cpu --audio samples/jfk.wav
```

## Input audio format

Stage 1 intentionally supports only uncompressed PCM16 WAV, mono, 16 kHz. Convert other formats with ffmpeg:

```bash
ffmpeg -i input_audio.ext -ar 16000 -ac 1 -c:a pcm_s16le samples/input.wav
```

## Metrics and output

Each run appends one record to:

- `results/benchmarks.csv` — spreadsheet-friendly table
- `results/benchmarks.jsonl` — one JSON object per line

When the application encounters an existing CSV with the older column layout, it preserves it as `benchmarks_v1.csv` and starts a new schema-v2 `benchmarks.csv`. Existing JSONL records remain in place; each line carries its own `schema_version`.

Metrics:
- model load time (ms), measured separately from inference
- audio duration (seconds)
- mean, median, min, max, sample standard deviation, coefficient of variation (CV), and P95 inference time (ms)
- P95 uses the nearest-rank method: sorted sample at rank ceil(0.95 × N); with 10 samples, P95 is the maximum
- CV = sample standard deviation / mean × 100%, useful for comparing run-to-run variability
- RTF = mean inference time / audio duration
- model, backend, audio path, thread count, warmup count, repeat count

Peak memory is not yet measured in this stage. It will be added with a platform-specific memory sampler in a later stage.

## Benchmark methodology

- Use the same audio file, model file, thread count, and decoding settings for CPU and Metal.
- Keep the Mac connected to power and close heavy background workloads.
- The first run is excluded from measured samples when warmup is enabled.
- Use at least 10 measured repetitions for exploratory comparisons. For a more stable estimate, use 30 or more; P95 is more informative with 100 or more samples.
- The reported standard deviation is the sample standard deviation (Bessel-corrected).
- RTF below 1.0 means inference is faster than the input audio duration.
- Do not compare results across different machines or materially different software builds without recording those differences.

## Important Metal note

A successful build does not prove that a run used Metal. Check whisper.cpp startup/system information for Metal support and verify that the Metal run completes. If Metal initialization fails, retain the CPU result and report the Metal failure rather than treating a CPU fallback as a Metal measurement.
