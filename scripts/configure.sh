#!/usr/bin/env bash
set -euo pipefail

# Configure CMake build directory. Usage: ./scripts/configure.sh [build-dir]
build_dir="${1:-build}"
script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
project_root="${script_dir%/scripts}"

cmake -S "$project_root" -B "$project_root/$build_dir" -DCMAKE_BUILD_TYPE=Debug
