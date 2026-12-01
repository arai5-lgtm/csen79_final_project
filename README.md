# CSEN 79 final project: order book (Project 1)

A matching engine for one stock symbol. It reads commands (BUY, SELL, MARKET, CANCEL,
BOOK, HISTORY, STATS) from standard input and prints results in the format of
`docs/OUTPUT_FORMAT.md`.

| Structure | Used for | Main (hand-built) | Alt (STL) |
| --- | --- | --- | --- |
| AVL tree | price levels, best price first | `include/team/AVLTree.hpp` | `include/team/std_map_tree.h` |
| Linked list | FIFO queue of orders at one price | `include/team/linked_listNew.hpp` (through the `include/team/team_list.h` adapter) | `include/team/stl_list.h` |
| Vector | trade log and each user's history | `include/team/Vector.hpp` | `include/team/StlVector.hpp` |

The order book itself is `include/team/order_book.h`, the command parser is
`include/team/commands.h`, and `src/main.cpp` reads the flags.

## Build and test

Needs a C++17 compiler and CMake 3.16 or later.

```sh
cmake -S . -B build
cmake --build build -j
./build/tests
```

Or run everything at once (build, unit tests, the class sample, and the command scripts on
both implementations):

```sh
sh scripts/build_and_test.sh
```

| Folder | What is in it |
| --- | --- |
| `include/team/` | our data structures, their STL versions, the order book and the command parser |
| `src/main.cpp` | reads the flags and starts the app |
| `tests/` | unit tests: `test_avl_tree.cpp`, `test_linked_list.cpp`, `test_vector.cpp`, `test_app.cpp` (plus the kit's `test_kit.cpp`) |
| `tests/scripts/` | small command files, each with its `.expected` output |
| `scripts/` | `build_and_test.sh`, `run_script_tests.sh`, `run_asan.sh`, `run_benchmarks.sh` |
| `bench/` | the benchmark program and plotting script |
| `results/` | benchmark CSVs and the M2/M3 plots |
| `logs/` | sanitizer logs |
| `docs/` | output format, roles and schedule, DDRs, performance analysis |
| `demo/demo.txt` | the command file we replay in class |

## Run

```sh
./build/app < samples/p1_demo.txt
./build/app < demo/demo.txt
```

Check against the sample (the expected file has `#` notes, so they are stripped first):

```sh
./build/app < samples/p1_demo.txt | grep -v '^STATS' | diff - <(grep -v -e '^# ' -e '^$' samples/p1_demo.expected.txt | sed 's/ *# .*//')
```

No output means a match.

Flags:

- `--quiet` prints nothing except `STATS` lines.
- `--impl=main` (default) uses the hand-built structures.
- `--impl=alt` swaps them for the STL versions (std::map, std::list, std::vector).

```sh
./build/app --impl=alt < demo/demo.txt
./build/app --quiet --impl=alt < build/workloads/W2_100000.txt
```

## Benchmarks

```sh
sh bench/run_benchmarks.sh
```

This generates W1, W2 and W3 with `gen_orderbook` at N = 1,000, 10,000, 100,000 and
1,000,000, all with `--seed 42`:

```sh
./build/gen_orderbook --workload W1 --n 100000 --seed 42 > build/workloads/W1_100000.txt
```

`bench` replays each file on both implementations (input loaded and parsed before the
clock starts, quiet mode, median of 5 runs) and writes:

- `results/results.csv`: M2 and M3 timings and counters
- `results/m1_ops.csv`: M1 average and max tree comparisons and visits per command type
- `results/m5_memory.csv`: M5 bytes per stored element, and tree heights
- `results/plots/m2_scaling.png` and `results/plots/m3_main_vs_alt.png`

## Sanitizer

`sh scripts/run_asan.sh` does the steps below and checks the logs. By hand:

On the ECC machines g++ cannot link AddressSanitizer (`libasan.so.6.0.0` is missing), so use clang++:

```sh
CXX=clang++ cmake -S . -B build-asan -DSANITIZE=ON
cmake --build build-asan -j
./build-asan/tests > logs/asan_tests.txt 2>&1
./build-asan/app --quiet < samples/p1_demo.txt > logs/asan_app.txt 2>&1
```
