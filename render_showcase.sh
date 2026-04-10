#!/usr/bin/env bash
set -euo pipefail

scene="${1:-testcases/showcase.txt}"
samples="${2:-48}"
use_nee="${3:-1}"
output_path="${4:-result/showcase.bmp}"

cmake -B build
cmake --build build -j

mkdir -p "$(dirname "$output_path")"

PA1_BVH_STATS=1 ./build/PA1 "$scene" "$output_path" "$samples" "$use_nee"
