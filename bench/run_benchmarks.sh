#!/bin/sh
# Generates W1, W2, W3 at N = 1k, 10k, 100k, 1M with fixed seeds, then runs the
# benchmark on both implementations and makes the plots.
# Run from the repo root after building: cmake -S . -B build && cmake --build build -j
set -e
SEED=42
mkdir -p build/workloads results/plots
rm -f results/results.csv results/m1_ops.csv results/m5_memory.csv
for w in W1 W2 W3; do
  for n in 1000 10000 100000 1000000; do
    f=build/workloads/${w}_${n}.txt
    ./build/gen_orderbook --workload $w --n $n --seed $SEED > $f
    ./build/bench $f $w results
  done
done
python3 bench/plot_results.py
