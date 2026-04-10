#!/usr/bin/env bash
set -euo pipefail

scene="${1:-testcases/bvh_benchmark.txt}"
samples="${2:-1}"
use_nee="${3:-1}"

cmake -B build
cmake --build build -j

mkdir -p output/benchmarks result/benchmarks

run_case() {
    local mode="$1"
    local image_path="output/benchmarks/${mode}.bmp"
    local log_path="result/benchmarks/${mode}.log"

    if [[ "$mode" == "bvh_on" ]]; then
        PA1_BVH_STATS=1 ./build/PA1 "$scene" "$image_path" "$samples" "$use_nee" | tee "$log_path"
    else
        PA1_BVH_STATS=1 PA1_DISABLE_BVH=1 ./build/PA1 "$scene" "$image_path" "$samples" "$use_nee" | tee "$log_path"
    fi
}

run_case bvh_on
run_case bvh_off

on_time="$(grep 'Render time:' result/benchmarks/bvh_on.log | awk '{print $3}')"
off_time="$(grep 'Render time:' result/benchmarks/bvh_off.log | awk '{print $3}')"
speedup="$(awk -v on="$on_time" -v off="$off_time" 'BEGIN { if (on > 0) printf "%.2f", off / on; else printf "0.00"; }')"

cat > result/benchmarks/summary.txt <<EOF
Scene: $scene
Samples: $samples
NEE: $use_nee
BVH on render time:  ${on_time}s
BVH off render time: ${off_time}s
Speedup: ${speedup}x
EOF

cat result/benchmarks/summary.txt
