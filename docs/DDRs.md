# Design decision records

## DDR 1: Price-level AVL tree (Izzy)

**Requirement and mix.** Match against the best price first, and walk the top N levels for `BOOK`.
About 67% limit orders, 30% cancels, 2% market orders and 1% queries.

**Candidates and prediction.** AVL tree, std::map (red-black tree), plain BST, sorted array, or heap.
Both trees are O(log L). We predicted the AVL tree would do fewer comparisons because it is
shorter, but std::map would still be 10-15% faster.

**Verdict and surprise.** The tree's height stayed at 17 on W2 with 97,536 levels, where a plain BST would
reach depth 97,536. We cached the best node, so `best()` is O(1). The AVL tree did fewer comparisons
than std::map (13.7 vs 17.8 per W2 limit order at 1M), and the whole main build was 7-24% slower
than the STL build. Each node takes 144 B, which is 8 B less than a std::map node (152 B).

## DDR 2: Price-queue linked list (Arvin)

**Requirement and mix.** Orders at one price fill oldest first, and any order can be cancelled. W2 at 100k
has 86k pushes, 10k cancels and 2.6k market sweeps.

**Candidates and prediction.** std::vector: a cancel shifts everything behind the cancelled order, which is O(k). A linked list
with a handle per order: push, pop and cancel are all O(1). We predicted about the same speed as
std::list (1.0x).

**Verdict and surprise.** Push, pop and cancel stayed O(1). A cancel is one visit at any queue
length (erase by handle). We measured it 2-12% slower than std::list, close to our 1.0x guess.
Memory is 93.7 B per order, the same as std::list (the order plus two pointers).

## DDR 3: Trade log and history vector (Anjika)

**Requirement and mix.** Record every fill in order. `HISTORY <user> [n]` costs only that user's events.
About 99% appends and 1% reads of the last n, with no inserts or removes in the middle, so a dynamic array fits.

**Candidates and prediction.** Our vector, std::vector, or a linked list. All three append in O(1).
We predicted far fewer allocations than a list (about 18 vs 100,000 at N = 100k) and about
1.5x less memory, at 44.2 B per trade.

**Verdict and surprise.** Append stayed O(1), and memory matched std::vector at 44.2 B per trade.
379,963 trades took about 20 allocations, where a list would take 379,963. The surprise was that
starting at capacity 1 caused many small resizes per user history (3,806 in 10k commands). That
is one source of the gap between main and alt.
