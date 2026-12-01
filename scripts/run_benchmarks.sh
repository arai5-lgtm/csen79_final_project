#!/bin/sh
# Regenerates the seeded workloads (W1, W2, W3 at N = 1k..1M, seed 42), runs the benchmark
# on both implementations, and remakes the CSVs and plots in results/.
# The real script lives in bench/; this is a shortcut. Run from the project root after building.
exec sh bench/run_benchmarks.sh
