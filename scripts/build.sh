#!/bin/bash

set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
mode=${1:-debug}
if (( $# )); then shift; fi
args=(-DASSIMP_BUILD_TESTS=OFF -DASSIMP_BUILD_ASSIMP_TOOLS=OFF
      -DGLFW_BUILD_DOCS=OFF -DZYKLON_BUILD_TESTS=ON)
case "$mode" in
    debug)
        args+=(-DCMAKE_BUILD_TYPE=Debug -DASSIMP_NO_EXPORT=ON
               -DASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT=OFF
               -DASSIMP_BUILD_GLTF_IMPORTER=ON)
        ;;
    full) args+=(-DCMAKE_BUILD_TYPE=Debug) ;;
    release) args+=(-DCMAKE_BUILD_TYPE=Release) ;;
    *) echo "Usage: $0 [debug|full|release] [targets...]" >&2; exit 2 ;;
esac

dir="$root/build/local-$mode"
launcher=$(command -v ccache || command -v sccache || true)
if [[ ! -f "$dir/CMakeCache.txt" || "$0" -nt "$dir/.configured" ||
      ! -f "$dir/.configured" || "$(cat "$dir/.configured")" != "$launcher" ]]; then
    if [[ ! -f "$dir/CMakeCache.txt" ]] && command -v ninja >/dev/null; then
        args+=(-G Ninja)
    fi
    cmake -S "$root" -B "$dir" "${args[@]}" \
        -DZYKLON_OUTPUT_ROOT="$dir/bin" \
        -DCMAKE_C_COMPILER_LAUNCHER="$launcher" \
        -DCMAKE_CXX_COMPILER_LAUNCHER="$launcher"
    printf '%s\n' "$launcher" > "$dir/.configured"
fi

if (( $# == 0 )); then set -- Sandbox Gravity; fi
jobs=${CMAKE_BUILD_PARALLEL_LEVEL:-$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)}
cmake --build "$dir" --parallel "$jobs" --target "$@"
