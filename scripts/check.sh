#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source scripts/toolchain-env.sh

scripts/build-native.sh
scripts/build-wasm.sh
npm --prefix web test
npm --prefix web run build

if [[ "${1:-}" == "--browser" ]]; then
  if [[ -d "$PWD/build/browsers" ]]; then
    export PLAYWRIGHT_BROWSERS_PATH="${PLAYWRIGHT_BROWSERS_PATH:-$PWD/build/browsers}"
  fi
  npm --prefix web run test:browser
fi
