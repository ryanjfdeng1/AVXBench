# Benchmark Result Schema

Stage 1 writes one record per model/backend run to CSV and JSON Lines.

Current JSONL schema version: **3**.

Fields:
- `schema_version`: 3
- `model`: tiny or base
- `backend`: requested backend (`cpu` or `metal`)
- `model_path`, `audio_path`
- `threads`, `warmup`, `repeats`
- `model_load_ms`
- `audio_duration_seconds`
- `mean_inference_ms`, `min_inference_ms`, `max_inference_ms`, `median_inference_ms`, `stddev_inference_ms`, `cv_inference_percent`, `p95_inference_ms`
- `rtf`: mean inference time in seconds / audio duration in seconds
- `metal_available`: whether a Metal backend device was registered at runtime
- `metal_device`: registered Metal device name, or an empty string when unavailable
- `backend_verified`: true when the requested CPU path completed, or when a Metal device was registered and the benchmark completed

The Metal fields verify runtime device registration and successful benchmark completion; they do **not** prove that every graph operation was offloaded to Metal. Check whisper.cpp runtime logs when interpreting GPU utilization.

When the CSV header changes, the previous file is archived as `benchmarks_v2.csv`. If that archive already exists, AVXBench stops rather than overwriting it.

Peak memory and full host/compiler metadata are deferred until a reproducible sampler is implemented. Do not interpret missing metrics as zero.
