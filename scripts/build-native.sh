#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

declare -a compiler_args=()
build_dir=build/native
# Apple's compiler shim can point at an older compiler than its installed SDK.
# The local Emscripten LLVM also has the Apple Silicon code generation backend.
if [[ -z "${CXX:-}" && "$(uname -s)-$(uname -m)" == "Darwin-arm64" ]]; then
  if [[ -n "${EMSDK:-}" && -x "$EMSDK/upstream/bin/clang++" ]]; then
    sdk_path="$(xcrun --show-sdk-path)"
    macos_major="$(sw_vers -productVersion | cut -d. -f1)"
    compiler_args+=(
      "-DCMAKE_CXX_COMPILER=$EMSDK/upstream/bin/clang++"
      "-DCMAKE_CXX_COMPILER_TARGET=arm64-apple-macos$macos_major"
      "-DCMAKE_OSX_SYSROOT=$sdk_path"
    )
    build_dir=build/native-modern
  fi
fi

cmake -S . -B "$build_dir" -DCMAKE_BUILD_TYPE=Debug "${compiler_args[@]}"
cmake --build "$build_dir" --parallel
ctest --test-dir "$build_dir" --output-on-failure
"$build_dir/content-check" content/glade.world content/glade.questions
