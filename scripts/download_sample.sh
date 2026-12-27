#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
SAMPLE_DIR="$ROOT_DIR/samples"
TARGET="$SAMPLE_DIR/jfk.wav"
URL="https://raw.githubusercontent.com/ggml-org/whisper.cpp/master/samples/jfk.wav"
mkdir -p "$SAMPLE_DIR"
if [[ -s "$TARGET" ]]; then
  echo "Sample already present: $TARGET"
  exit 0
fi
echo "Downloading the public whisper.cpp JFK sample..."
curl -L --fail --retry 3 --output "$TARGET.part" "$URL"
mv "$TARGET.part" "$TARGET"
echo "Saved: $TARGET"
