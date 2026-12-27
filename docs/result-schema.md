# Benchmark Result Schema

Stage 1 writes one record per model/backend run to CSV and JSON Lines.

Fields:
- `schema_version`: currently 1
- `model`: tiny or base
- `backend`: cpu or metal
- `model_path`, `audio_path`
- `threads`, `warmup`, `repeats`
- `model_load_ms`
- `audio_duration_seconds`
- `mean_inference_ms`, `min_inference_ms`, `max_inference_ms`, `p95_inference_ms`
- `rtf`: mean inference time in seconds / audio duration in seconds

Peak memory and full host/compiler metadata are intentionally deferred until a portable and reproducible sampler is implemented. Do not interpret missing metrics as zero.
