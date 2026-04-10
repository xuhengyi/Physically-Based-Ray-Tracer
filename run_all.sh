#!/usr/bin/env bash
set -euo pipefail

cmake -B build
cmake --build build -j

# Render the default sample scenes.
mkdir -p output

build/PA1 testcases/depth.txt output/depth.bmp 200 1
build/PA1 testcases/final.txt output/final.bmp 200 1
build/PA1 testcases/scene_bumpMap.txt output/bumpMap.bmp 200 1
build/PA1 testcases/normalMap.txt output/normalMap.bmp 200 1

# Optional:
# bash benchmark_bvh.sh
# bash render_showcase.sh
