# Performance analysis

All numbers come from `results/` (`results.csv`, `m1_ops.csv`, `m5_memory.csv`). They were
measured on the SCU ECC machines (Intel i9-11900, g++ 11.5, Release `-O2`, counters on). Each
workload was generated with `gen_orderbook --seed 42` at N = 1,000, 10,000, 100,000 and
1,000,000 commands, loaded before the clock started, replayed with `--quiet`, and timed as
the median of 5 runs. `sh scripts/run_benchmarks.sh` regenerates everything.

Workloads: **W1** realistic mix (about 67% limit orders, 30% cancels, 2% market, 1% queries),
**W2** trending prices (the bid side keeps adding new price levels), **W3** 90% cancels.

L = number of price levels on one side, k = orders at one price, h = events for one user.

## 1. Each required command, its structure, and its cost

| Command | What the app does | Structures used | Expected cost |
| --- | --- | --- | --- |
| `BUY` / `SELL` (limit) | match against the best opposite price while it crosses, then rest the remainder | AVL tree finds/creates the price level; linked list appends to that level's queue | O(log L) to find the level, O(1) to append, O(1) per fill |
| `MARKET BUY/SELL` | sweep the opposite side best price first until filled or empty | AVL `best()` (cached, O(1)); list `pop_front` per filled order; tree `erase` for each emptied level | O(1) per fill + O(log L) per emptied level |
| `CANCEL <id>` | find the order, unlink it, drop the level if it becomes empty | hash map id → list handle; AVL find for its level; linked list erase by handle; AVL erase if the level empties | O(log L) to find the level, O(1) to unlink |
| `BOOK [n]` | print the top n levels of each side | AVL in-order walk that stops after n | O(n + log L) |
| `HISTORY <user> [n]` | print one user's events, oldest first | hash map user → that user's vector | O(h), and only that user's events |
| every fill | append to the trade log and both users' histories | vector `push_back` | O(1) amortized (capacity doubles) |

## 2. M1: operation counts per command (N = 1,000,000, our structures)

| Workload | Command | Count | Avg / max comparisons | Avg / max visits |
| --- | --- | --- | --- | --- |
| W1 | LIMIT | 671,634 | 7.1 / 25 | 5.7 / 43 |
| W1 | CANCEL | 297,592 | 5.1 / 32 | 3.3 / 22 |
| W1 | BOOK | 5,075 | 0 / 0 | 28.2 / 32 |
| W2 | LIMIT | 864,577 | 13.7 / 20 | 12.2 / 18 |
| W2 | MARKET | 26,400 | 6.9 / 52 | 13.2 / 98 |
| W2 | CANCEL | 99,030 | 16.0 / 62 | 10.4 / 43 |
| W3 | LIMIT | 500,068 | 1.1 / 16 | 1.0 / 22 |
| W3 | CANCEL | 474,457 | 5.8 / 16 | 2.9 / 8 |

- A W2 limit order never needs more than 20 comparisons, even with 97,536 bid levels. The
  base-2 log of 97,536 is about 16.6, and the tree's height stayed at 17, so the AVL balancing works.
- `BOOK` does no comparisons: the tree is already sorted, so it only walks nodes.
- `HISTORY` does no tree work at all (0 comparisons, 0 visits).
- The linked list never compares anything. Each push is one allocation, and each cancel is one
  visit, however long the queue is.
- MARKET and CANCEL have higher maximums because they can empty a price level, and
  removing a level from the tree costs extra comparisons and a rebalance.

## 3. M2: scaling from N = 1,000 to 1,000,000

Average tree comparisons + visits per command (our structures):

| Workload | 1k | 10k | 100k | 1M |
| --- | --- | --- | --- | --- |
| W2 trending | 15 | 19 | 22 | 26 |
| W1 realistic | 13 | 14 | 14 | 11 |
| W3 cancels | 5 | 5 | 6 | 6 |

Time per command in nanoseconds (our structures / STL):

| Workload | 1k | 10k | 100k | 1M |
| --- | --- | --- | --- | --- |
| W1 | 230 / 206 | 209 / 187 | 188 / 168 | 266 / 241 |
| W2 | 263 / 242 | 253 / 218 | 252 / 214 | 405 / 328 |
| W3 | 147 / 126 | 128 / 117 | 105 / 98 | 114 / 101 |

- On W2 the book keeps growing, and work per command grows by about 3 to 4 steps for every 10x more
  data (15 → 26 for 1,000x). That is the O(log L) growth we predicted.
- W1 and W3 stay flat, because their prices stay in a narrow range and the tree barely
  grows. W1 at 1M has only about 200 levels per side.
- Time per command stays about the same from 1k to 100k, then rises at 1M on every workload.
  Step counts do not jump there. At 1M, W2 holds 744,088 resting orders (about 84 MB
  of nodes), which no longer fit in the CPU cache, so each step waits on main memory.
- Plot: `results/plots/m2_scaling.png` (log-log, time per command vs N).

## 4. M3: our structures vs the STL (`--impl=main` vs `--impl=alt`)

| Workload | 1k | 10k | 100k | 1M |
| --- | --- | --- | --- | --- |
| W1 | +12% | +12% | +11% | +10% |
| W2 | +9% | +16% | +18% | +24% |
| W3 | +16% | +10% | +7% | +13% |

(+x% means our version took x% longer per command than std::map + std::list + std::vector.)

- Both versions print identical output and identical final books on every workload (checked
  by `tests/test_app.cpp` and `scripts/run_script_tests.sh`).
- Our AVL tree does fewer comparisons than std::map: on W2 at 1M, 13.7 vs 17.8 per limit order.
  It compares a key once and stops when it finds a match, and `best()` is cached. std::map
  only uses `<`, so it needs an extra check to confirm equality.
- It is still 7-24% slower overall. Our counters add work on every step, the tree's insert and
  erase are recursive, and the STL containers are heavily tuned. The gap is largest on W2 at 1M,
  where the tree is biggest.
- Plot: `results/plots/m3_main_vs_alt.png`.

## 5. M4: worst case

- **Tree:** W2 adds 97,536 rising price levels. A plain BST would turn into a list of depth 97,536.
  The AVL tree stayed at height 17, with 13.7 average comparisons per limit order.
- **List:** cancelling by handle is one list visit at any queue length, even with 744,088 orders
  resting on W2 at 1M. The rest of a cancel's cost is tree work: finding the order's price
  level (10.4 tree visits on average), and removing the level if it is now empty.
- **Vector:** the trade log doubles its capacity, so 379,963 W1 trades needed only about 20
  allocations (a linked list would need 379,963).

## 6. M5: memory per element (N = 1,000,000)

| Structure | Ours | STL |
| --- | --- | --- |
| AVL tree node (W2 bid side) | 144.0 B | 152.0 B (std::map) |
| Order in a price queue (W2) | 93.7 B | 93.7 B (std::list) |
| Trade in the trade log (W1) | 44.2 B | 44.2 B (std::vector) |

- The AVL node is 8 bytes smaller than a std::map node, because it stores no parent pointer or color, only two child pointers and a height.
- The list node matches std::list (the order plus two pointers).
- The vector matches std::vector, since both double their capacity. The extra space comes from
  that unused capacity.

## 7. Correctness evidence

- 42 unit test cases, 43,730 assertions, all passing (`./build/tests`).
- The class sample `samples/p1_demo.txt` matches its expected output exactly.
- Six command scripts in `tests/scripts/` pass on both `--impl=main` and `--impl=alt`.
- AddressSanitizer + UBSan logs in `logs/` are clean (no leaks, no memory errors).
