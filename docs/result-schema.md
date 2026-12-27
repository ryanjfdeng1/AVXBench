# Benchmark Result Schema

The initial schema is a design note; machine-readable result output will be added with the real inference benchmark.

Each run should record:

- `schema_version`
- `timestamp_utc`
- `git_commit`
- `host`: device, CPU/SoC, memory, OS version
- `build`: compiler, compiler version, build type, dependency revisions
- `backend`: CPU, Metal, CUDA, or another backend
- `model`: model name, quantization, model file checksum
- `input`: audio identifier/checksum, sample rate, duration
- `decode`: language, thread count, decoding options
- `measurement`: warmups, repetitions, load time, inference time, RTF, latency statistics, peak memory where available
- `correctness`: success status and a transcription comparison/reference where applicable

RTF = inference time in seconds / input audio duration in seconds.
