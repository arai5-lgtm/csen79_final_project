#!/bin/sh
# Builds the project (Release), runs the unit tests, checks the class sample, and runs
# every command script in tests/scripts on both implementations.
# Run from the project root: sh scripts/build_and_test.sh
set -e
cmake -S . -B build
cmake --build build -j
./build/tests

echo "== class sample p1_demo (the expected file has # notes, so strip them first)"
grep -v -e '^# ' -e '^$' samples/p1_demo.expected.txt | sed 's/ *# .*//' > build/p1_expected.txt
./build/app < samples/p1_demo.txt | grep -v '^STATS' > build/p1_actual.txt
diff build/p1_actual.txt build/p1_expected.txt && echo "PASS sample p1_demo"

echo "== command scripts"
sh scripts/run_script_tests.sh
