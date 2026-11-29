#pragma once

// Order book for one symbol: matching, resting, cancelling and history.
//
// Data structures (Impl selects the version of each):
//   price levels         Tree<price, Level>   asks lowest first, bids highest first
//   orders at one price  List<Order>          FIFO, oldest at the front
//   trade log, history   Seq<...>             append only
//   id -> resting order  std::unordered_map   O(1) lookup for CANCEL
//   user -> history      std::unordered_map   HISTORY only touches that user
//
// Prices are stored as integer cents, never as double.

#include <cstddef>
#include <functional>
#include <ostream>
#include <string>
#include <unordered_map>
#include <unordered_set>

#include "kit/counters.h"
#include "team/AVLTree.hpp"
#include "team/StlVector.hpp"
#include "team/Vector.hpp"
#include "team/std_map_tree.h"
#include "team/stl_list.h"

namespace team {

// --impl=main: the team's hand-built structures.
struct MainImpl {
    template <class K, class V, class C> using Tree = AVLTree<K, V, C>;
    template <class T> using List = StlList<T>;  // replace with the hand-built linked list when it is merged
    template <class T> using Seq = Vector<T>;
};

// --impl=alt: the STL wrappers.
struct AltImpl {
    template <class K, class V, class C> using Tree = StdMapTree<K, V, C>;
    template <class T> using List = StlList<T>;
    template <class T> using Seq = StlVector<T>;
};

// Prints a price in cents as dollars with two decimals, e.g. 5010 -> 50.10.
inline void print_price(std::ostream& out, long long cents) {
    long long frac = cents % 100;
    out << cents / 100 << '.' << (frac < 10 ? "0" : "") << frac;
}

template <class Impl>
class OrderBook {
public:
    OrderBook(std::ostream& out, bool quiet) : out_(out), quiet_(quiet) {}

    // Called once per command (not for blank or # lines). Returns its number.
    long long next_command() { return ++command_no_; }

    void error(const std::string& msg) {
        if (!quiet_) out_ << "ERROR " << msg << '\n';
    }

    // BUY / SELL: match, then rest what is left.
    void limit(const std::string& user, long long id, bool buy, long long qty, long long price) {
        if (!new_id(id)) return;
        add_event(user, {command_no_, PLACE, id, buy, qty, price});
        Order o{id, user, buy, qty, price};
        if (buy) match(asks_, o, true);
        else match(bids_, o, true);
        if (o.qty == 0) return;
        if (buy) rest(bids_, o);
        else rest(asks_, o);
        if (!quiet_) {
            out_ << "REST " << id << ' ' << o.qty << ' ';
            print_price(out_, price);
            out_ << '\n';
        }
    }

    // MARKET BUY / SELL: match at any price; the rest is discarded.
    void market(const std::string& user, long long id, bool buy, long long qty) {
        if (!new_id(id)) return;
        add_event(user, {command_no_, PLACE, id, buy, qty, -1});
        Order o{id, user, buy, qty, -1};
        if (buy) match(asks_, o, false);
        else match(bids_, o, false);
        if (o.qty == 0) return;
        add_event(user, {command_no_, UNFILLED, id, buy, o.qty, -1});
        if (!quiet_) out_ << "UNFILLED " << id << ' ' << o.qty << '\n';
    }

    void cancel(long long id) {
        auto it = resting_.find(id);
        if (it == resting_.end()) {
            if (!quiet_) out_ << "ERROR unknown order " << id << '\n';
            return;
        }
        Resting r = it->second;
        resting_.erase(it);
        long long qty = r.buy ? remove_order(bids_, r) : remove_order(asks_, r);
        if (!quiet_) out_ << "CANCELLED " << id << ' ' << qty << '\n';
    }

    // BOOK [depth]: best `depth` asks (lowest first), then best bids (highest first).
    void book(std::size_t depth) {
        auto print_level = [this](const char* side, const long long& price, const Level& lvl) {
            if (quiet_) return;
            out_ << side << ' ';
            print_price(out_, price);
            out_ << ' ' << lvl.total << ' ' << lvl.orders.size() << '\n';
        };
        asks_.traverse_top_n(depth, [&](const long long& p, const Level& l) { print_level("ASK", p, l); });
        bids_.traverse_top_n(depth, [&](const long long& p, const Level& l) { print_level("BID", p, l); });
        if (!quiet_) out_ << "END\n";
    }

    // HISTORY <user> [n]: that user's events, oldest first. n < 0 means all of them.
    void history(const std::string& user, long long n) {
        auto it = history_.find(user);
        if (quiet_) return;
        if (it != history_.end()) {
            const auto& events = it->second;
            std::size_t start = 0;
            if (n >= 0 && events.size() > static_cast<std::size_t>(n)) start = events.size() - n;
            for (std::size_t i = start; i < events.size(); ++i) print_event(events[i]);
        }
        out_ << "END\n";
    }

    // STATS is printed even with --quiet.
    void stats() {
        out_ << "STATS commands=" << command_no_ << " resting_orders=" << resting_.size()
             << " ask_levels=" << asks_.size() << " bid_levels=" << bids_.size()
             << " trades=" << trades_.size() << '\n';
        asks_.stats().print(out_, "STATS ask_tree");
        bids_.stats().print(out_, "STATS bid_tree");
        queue_stats().print(out_, "STATS order_queues");
        trades_.stats().print(out_, "STATS trade_log");
        history_stats().print(out_, "STATS histories");
    }

    // All counters added together, for the benchmark.
    kit::Counters total_stats() const {
        kit::Counters total;
        total += asks_.stats();
        total += bids_.stats();
        total += trades_.stats();
        total += history_stats();
        total += queue_stats();  // after the trees: walking them adds tree visits
        return total;
    }

    // Read access for the benchmark and the tests.
    const auto& asks() const { return asks_; }
    const auto& bids() const { return bids_; }
    const auto& trades() const { return trades_; }
    std::size_t resting_count() const { return resting_.size(); }

private:
    struct Order {
        long long id;
        std::string user;
        bool buy;
        long long qty;    // quantity still open
        long long price;  // cents, -1 for a market order
    };

    using Queue = typename Impl::template List<Order>;

    struct Level {
        Queue orders;         // oldest first
        long long total = 0;  // sum of qty at this price
    };

    using AskTree = typename Impl::template Tree<long long, Level, std::less<long long>>;
    using BidTree = typename Impl::template Tree<long long, Level, std::greater<long long>>;

    // Where a resting order sits, so CANCEL can go straight to it.
    struct Resting {
        bool buy;
        long long price;
        typename Queue::Handle handle;
    };

    enum Kind { PLACE, FILL, CANCEL, UNFILLED };

    struct Event {
        long long command = 0;
        Kind kind = PLACE;
        long long id = 0;
        bool buy = false;
        long long qty = 0;
        long long price = 0;  // -1 for MKT
    };

    struct Trade {
        long long buy_id = 0;
        long long sell_id = 0;
        long long qty = 0;
        long long price = 0;
    };

    // Ids must be unique across every order ever placed, including cancelled ones.
    bool new_id(long long id) {
        if (used_ids_.insert(id).second) return true;
        if (!quiet_) out_ << "ERROR duplicate id " << id << '\n';
        return false;
    }

    void add_event(const std::string& user, const Event& e) { history_[user].push_back(e); }

    // Fills o against the best levels of the opposite side, oldest order first at
    // each price. A limit order stops at the first level that no longer crosses.
    template <class Tree>
    void match(Tree& side, Order& o, bool is_limit) {
        while (o.qty > 0) {
            auto best = side.best();
            if (!best.first) break;
            long long level_price = *best.first;
            if (is_limit && (o.buy ? level_price > o.price : level_price < o.price)) break;
            Level* lvl = best.second;
            while (o.qty > 0 && !lvl->orders.empty()) {
                Order& resting = lvl->orders.front();
                long long fill = o.qty < resting.qty ? o.qty : resting.qty;
                long long buy_id = o.buy ? o.id : resting.id;
                long long sell_id = o.buy ? resting.id : o.id;
                trades_.push_back({buy_id, sell_id, fill, level_price});
                if (!quiet_) {
                    out_ << "TRADE " << buy_id << ' ' << sell_id << ' ' << fill << ' ';
                    print_price(out_, level_price);
                    out_ << '\n';
                }
                // Buyer's FILL first, then the seller's, same order as the TRADE line.
                if (o.buy) {
                    add_event(o.user, {command_no_, FILL, o.id, true, fill, level_price});
                    add_event(resting.user, {command_no_, FILL, resting.id, false, fill, level_price});
                } else {
                    add_event(resting.user, {command_no_, FILL, resting.id, true, fill, level_price});
                    add_event(o.user, {command_no_, FILL, o.id, false, fill, level_price});
                }
                o.qty -= fill;
                resting.qty -= fill;
                lvl->total -= fill;
                if (resting.qty == 0) {
                    resting_.erase(resting.id);
                    lvl->orders.pop_front();
                }
            }
            if (lvl->orders.empty()) erase_level(side, level_price, lvl);
        }
    }

    template <class Tree>
    void rest(Tree& side, const Order& o) {
        Level* lvl = side.get_or_insert(o.price);
        typename Queue::Handle h = lvl->orders.push_back(o);
        lvl->total += o.qty;
        resting_[o.id] = Resting{o.buy, o.price, h};
    }

    // Takes a cancelled order out of its level. Returns the quantity it still had.
    template <class Tree>
    long long remove_order(Tree& side, const Resting& r) {
        Level* lvl = side.find(r.price);
        Order& o = lvl->orders.get(r.handle);
        long long qty = o.qty;
        add_event(o.user, {command_no_, CANCEL, o.id, o.buy, qty, o.price});
        lvl->total -= qty;
        lvl->orders.erase(r.handle);
        if (lvl->orders.empty()) erase_level(side, r.price, lvl);
        return qty;
    }

    // Removes an empty level, keeping its queue's counters first.
    template <class Tree>
    void erase_level(Tree& side, long long price, Level* lvl) {
        old_queue_stats_ += lvl->orders.stats();
        side.erase(price);
    }

    // Counters of every queue, including queues of levels already removed.
    kit::Counters queue_stats() const {
        kit::Counters total = old_queue_stats_;
        auto add = [&total](const long long&, const Level& l) { total += l.orders.stats(); };
        asks_.traverse_top_n(asks_.size(), add);
        bids_.traverse_top_n(bids_.size(), add);
        return total;
    }

    kit::Counters history_stats() const {
        kit::Counters total;
        for (const auto& entry : history_) total += entry.second.stats();
        return total;
    }

    void print_event(const Event& e) {
        out_ << '#' << e.command << ' ';
        switch (e.kind) {
            case PLACE:
                out_ << "PLACE " << e.id << (e.buy ? " BUY " : " SELL ") << e.qty << ' ';
                if (e.price < 0) out_ << "MKT";
                else print_price(out_, e.price);
                break;
            case FILL:
                out_ << "FILL " << e.id << ' ' << e.qty << ' ';
                print_price(out_, e.price);
                break;
            case CANCEL:
                out_ << "CANCEL " << e.id << ' ' << e.qty;
                break;
            case UNFILLED:
                out_ << "UNFILLED " << e.id << ' ' << e.qty;
                break;
        }
        out_ << '\n';
    }

    std::ostream& out_;
    bool quiet_;
    long long command_no_ = 0;

    AskTree asks_;
    BidTree bids_;
    typename Impl::template Seq<Trade> trades_;
    std::unordered_map<std::string, typename Impl::template Seq<Event>> history_;
    std::unordered_map<long long, Resting> resting_;
    std::unordered_set<long long> used_ids_;
    kit::Counters old_queue_stats_;
};

}  // namespace team
