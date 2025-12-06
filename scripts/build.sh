#!/usr/bin/env bash
set -euo pipefail

# Build the project. Usage: ./scripts/build.sh [build-dir]
build_dir="${1:-build}"
script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
project_root="${script_dir%/scripts}"

if [[ ! -f "$project_root/$build_dir/CMakeCache.txt" ]];
then
    echo "Configuring CMake in $build_dir ..."
    "$script_dir/configure.sh" "$build_dir"
fi

cmake --build "$project_root/$build_dir" --config Debug -- -j"${NUM_CORES:-$(nproc)}"
