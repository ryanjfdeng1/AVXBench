#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
MODEL_DIR="$ROOT_DIR/models"
mkdir -p "$MODEL_DIR"

download_model() {
  name="$1"
  target="$MODEL_DIR/ggml-$name.bin"
  url="https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-$name.bin"
  if [[ -s "$target" ]]; then
    echo "Already present: $target"
    return
  fi
  echo "Downloading Whisper $name model..."
  curl -L --fail --retry 3 --output "$target.part" "$url"
  mv "$target.part" "$target"
  echo "Saved: $target"
}

download_model tiny
download_model base
echo "Models are ready in $MODEL_DIR"
