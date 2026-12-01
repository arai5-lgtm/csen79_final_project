#!/bin/sh
# Runs each tests/scripts/*.txt through the app with --impl=main and --impl=alt and
# compares the output (STATS lines left out) with the matching .expected file.
# Run from the project root after building.
fail=0
for f in tests/scripts/*.txt; do
  exp="${f%.txt}.expected"
  for impl in main alt; do
    if ./build/app --impl=$impl < "$f" | grep -v '^STATS' | diff -q - "$exp" > /dev/null; then
      echo "PASS $impl $f"
    else
      echo "FAIL $impl $f"
      fail=1
    fi
  done
done
exit $fail
