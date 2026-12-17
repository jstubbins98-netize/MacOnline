#!/bin/sh
# Use the workspace-local 68K installation, without changing the host compiler.
set -eu
cd "$(dirname "$0")"
base=$(cd ../.local/Retro68-build && pwd)
root="$base/toolchain"
export PATH="$root/bin:$PATH"
export LD_LIBRARY_PATH="$base/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
cmake -S . -B build -DRETRO68_ROOT="$root" \
  -DCMAKE_TOOLCHAIN_FILE="$root/m68k-apple-macos/cmake/retro68.toolchain.cmake"
cmake --build build --parallel 4 "$@"
