#!/usr/bin/env bash

cmake -B build
cmake --build build

# Run all testcases. 
# You can comment some lines to disable the run of specific examples.
mkdir -p output


build/PA1 testcases/depth.txt output/depth.bmp 200 1
build/PA1 testcases/final.txt output/final.bmp 200 1
build/PA1 testcases/scene_bumpMap.txt output/bumpMap.bmp 200 1
build/PA1 testcases/normalMap.txt output/normalMap.bmp 200 1
