# Contributions

**Izzy (structures lead).** Built the AVL tree that holds the price levels on each side of the book
(`include/team/AVLTree.hpp`): insert, find and erase with rotations to stay balanced, an in-order
walk for `BOOK`, a cached best node so the best price is O(1), operation counters, and a
`validate()` check of every AVL invariant. Wrote DDR 1 (price-level tree), the requirements slide
and the M4/M5 slide, and put together the team presentation.

**Arvin (quality lead).** Built the doubly linked list used as the first-in-first-out queue of
orders at each price (`include/team/linked_listNew.hpp`): push at the tail, pop at the head,
and erase by handle so a cancel never searches the queue. Wrote DDR 2 (price queue) and
presented the M1 operation counts.

**Anjika (benchmark lead).** Built the growable array used for the trade log and for each
user's history (`include/team/Vector.hpp`), with doubling growth and counters for allocations,
moves and resizes, and fixed the STL vector wrapper's counters and memory reporting
(`include/team/StlVector.hpp`). Wrote DDR 3 (trade log and history) and the architecture slide.

**Ryan (app lead).** Built the order book application around the three structures
(`include/team/order_book.h`, `include/team/commands.h`, `src/main.cpp`): matching, resting,
cancelling, BOOK, HISTORY and STATS, the `--quiet` and `--impl=main|alt` flags, and the hash
maps from order id and user to their data. Wrote the benchmark program and scripts, ran the
benchmarks on the ECC machines, made the plots, wrote the unit tests and command scripts,
connected the linked list to the app through `include/team/team_list.h`, ran the sanitizer,
and prepared and ran the demo.
