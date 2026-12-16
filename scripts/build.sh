#!/bin/bash

set -euo pipefail

script_path="${BASH_SOURCE[0]}"
root=$(cd "$(dirname "$script_path")/.." && pwd)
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

if git -C "$root" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
    submodule_status=$(git -C "$root" submodule status --recursive 2>/dev/null || true)
    if grep -qE '^[[:space:]]*-' <<< "$submodule_status"; then
        git -C "$root" submodule update --init --recursive
    fi
fi

dir="$root/build/local-$mode"
launcher=$(command -v ccache || command -v sccache || true)
if [[ ! -f "$dir/CMakeCache.txt" || "$script_path" -nt "$dir/.configured" ||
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

if (( $# == 0 )); then set -- Zyklon Sandbox Gravity; fi
jobs=${CMAKE_BUILD_PARALLEL_LEVEL:-$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)}
cmake --build "$dir" --parallel "$jobs" --target "$@"
