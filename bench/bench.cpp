// Benchmark: replays one workload file on both implementations.
//
//   ./build/bench <workload file> <workload name> [results dir]
//
// For each of --impl=main and --impl=alt it writes:
//   results/results.csv   M2/M3: median of 5 timed replays (kit::CsvWriter), counters for one run
//   results/m1_ops.csv    M1: average and max tree comparisons and visits per command type
//   results/m5_memory.csv M5: bytes per stored element, and the tree heights, at the end of the replay
//
// The file is read and parsed before the clock starts, and the book runs in
// --quiet mode, so nothing is printed in the timed part.

#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

#include "kit/bench.h"
#include "team/commands.h"
#include "team/order_book.h"

const int kRuns = 5;
const char* const kTypeNames[] = {"SKIP", "LIMIT", "MARKET", "CANCEL", "BOOK", "HISTORY", "STATS", "UNKNOWN", "BAD"};

// Opens a CSV for appending and writes the header if the file is new.
std::ofstream open_csv(const std::string& path, const std::string& header) {
    bool fresh = true;
    {
        std::ifstream probe(path);
        fresh = !probe || probe.peek() == std::ifstream::traits_type::eof();
    }
    std::ofstream out(path, std::ios::app);
    if (fresh) out << header << '\n';
    return out;
}

template <class Book>
std::uint64_t tree_comparisons(const Book& b) { return b.asks().stats().comparisons + b.bids().stats().comparisons; }

template <class Book>
std::uint64_t tree_visits(const Book& b) { return b.asks().stats().visits + b.bids().stats().visits; }

template <class Impl>
void bench_impl(const std::vector<team::Command>& cmds, std::uint64_t n, const std::string& workload,
                const std::string& impl, const std::string& dir) {
    using Book = team::OrderBook<Impl>;
    std::ostringstream sink;  // --quiet prints nothing here unless the workload has STATS
    std::unique_ptr<Book> book;

    // M2 / M3: time the whole replay.
    kit::Counters total;
    double ns = kit::median_ns(
        kRuns, [&] { book = std::make_unique<Book>(sink, true); },
        [&] { for (const auto& c : cmds) team::run_command(*book, c); },
        [&] { total += book->total_stats(); });
    kit::Counters per_run;
    per_run.comparisons = total.comparisons / kRuns;
    per_run.visits = total.visits / kRuns;
    per_run.allocations = total.allocations / kRuns;
    per_run.moves = total.moves / kRuns;
    for (const auto& [k, v] : total.extra) per_run.extra[k] = v / kRuns;
    kit::CsvWriter csv(dir + "/results.csv");
    csv.row({"team", "orderbook", workload, impl, n, "replay", kRuns, ns, per_run});

    // M1: one untimed replay, reading the tree counters before and after each command.
    struct PerType { std::uint64_t count = 0, cmp_sum = 0, cmp_max = 0, vis_sum = 0, vis_max = 0; };
    PerType per_type[9];
    book = std::make_unique<Book>(sink, true);
    for (const auto& c : cmds) {
        std::uint64_t cmp0 = tree_comparisons(*book), vis0 = tree_visits(*book);
        team::run_command(*book, c);
        std::uint64_t cmp = tree_comparisons(*book) - cmp0, vis = tree_visits(*book) - vis0;
        PerType& p = per_type[c.type];
        ++p.count;
        p.cmp_sum += cmp;
        p.vis_sum += vis;
        if (cmp > p.cmp_max) p.cmp_max = cmp;
        if (vis > p.vis_max) p.vis_max = vis;
    }
    std::ofstream m1 = open_csv(dir + "/m1_ops.csv",
        "workload,impl,n,command,count,avg_comparisons,max_comparisons,avg_visits,max_visits");
    for (int t = 1; t < 9; ++t) {
        const PerType& p = per_type[t];
        if (p.count == 0) continue;
        m1 << workload << ',' << impl << ',' << n << ',' << kTypeNames[t] << ',' << p.count << ','
           << double(p.cmp_sum) / p.count << ',' << p.cmp_max << ',' << double(p.vis_sum) / p.count << ','
           << p.vis_max << '\n';
    }

    // M5: memory of what is stored at the end of that replay.
    std::ofstream m5 = open_csv(dir + "/m5_memory.csv",
        "workload,impl,n,structure,elements,bytes,bytes_per_element,height");
    auto mem_row = [&](const std::string& name, std::size_t elements, std::size_t bytes, int height) {
        m5 << workload << ',' << impl << ',' << n << ',' << name << ',' << elements << ',' << bytes << ','
           << (elements ? double(bytes) / elements : 0.0) << ',' << height << '\n';
    };
    const auto& asks = book->asks();
    const auto& bids = book->bids();
    int ask_height = 0, bid_height = 0;
    if constexpr (std::is_same_v<Impl, team::MainImpl>) {  // std::map does not expose its height
        ask_height = asks.height();
        bid_height = bids.height();
    }
    mem_row("ask_tree", asks.size(), asks.memory_bytes(), ask_height);
    mem_row("bid_tree", bids.size(), bids.memory_bytes(), bid_height);
    std::size_t queue_bytes = 0;
    auto add_queue = [&queue_bytes](const long long&, const auto& level) { queue_bytes += level.orders.memory_bytes(); };
    asks.traverse_top_n(asks.size(), add_queue);
    bids.traverse_top_n(bids.size(), add_queue);
    mem_row("order_queues", book->resting_count(), queue_bytes, 0);
    if constexpr (std::is_same_v<Impl, team::MainImpl>) {  // StlVector has no memory_bytes() yet
        mem_row("trade_log", book->trades().size(), book->trades().memory_bytes(), 0);
    }

    std::cout << workload << " n=" << n << " impl=" << impl << ": " << ns / 1e6 << " ms, "
              << ns / n << " ns/op\n";
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "usage: bench <workload file> <workload name> [results dir]\n";
        return 2;
    }
    std::string dir = argc > 3 ? argv[3] : "results";
    std::vector<team::Command> cmds;
    for (const auto& line : kit::read_lines(argv[1])) {
        team::Command c = team::parse_command(line);
        if (c.type != team::Command::SKIP) cmds.push_back(c);
    }
    bench_impl<team::MainImpl>(cmds, cmds.size(), argv[2], "main", dir);
    bench_impl<team::AltImpl>(cmds, cmds.size(), argv[2], "alt", dir);
    return 0;
}
