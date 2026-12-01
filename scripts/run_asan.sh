#!/bin/sh
# Builds with AddressSanitizer + UBSan and saves the logs to logs/.
# On the ECC machines g++ cannot link ASan, so run with CXX=clang++ there:
#   CXX=clang++ sh scripts/run_asan.sh
set -e
cmake -S . -B build-asan -DSANITIZE=ON
cmake --build build-asan -j
mkdir -p logs
./build-asan/tests > logs/asan_tests.txt 2>&1
./build-asan/app --quiet < samples/p1_demo.txt > logs/asan_app.txt 2>&1
./build-asan/app < demo/demo.txt > logs/asan_demo.txt 2>&1
if grep -q -e 'ERROR: AddressSanitizer' -e 'LeakSanitizer' -e 'runtime error' logs/asan_*.txt; then
  echo "sanitizer found a problem, see logs/"; exit 1
fi
echo "sanitizer logs are clean"
