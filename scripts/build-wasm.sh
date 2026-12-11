#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
command -v emcmake >/dev/null || {
  echo "Activate Emscripten before building (see README.md)." >&2
  exit 1
}
emcmake cmake -S . -B build/wasm -DCMAKE_BUILD_TYPE=Release
cmake --build build/wasm --parallel
mkdir -p web/public/engine
cp build/wasm/workshop.mjs build/wasm/workshop.wasm web/public/engine/
