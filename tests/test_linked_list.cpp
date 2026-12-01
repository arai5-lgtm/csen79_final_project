// Tests for the hand-built linked list (linked_listNew.hpp) and the TeamList adapter that
// OrderBook uses as the FIFO queue at each price.
#include <list>
#include <random>
#include <utility>
#include <vector>

#include "doctest/doctest.h"
#include "team/linked_listNew.hpp"
#include "team/stl_list.h"
#include "team/team_list.h"

namespace {
struct Item {
    int id = 0;
    long long qty = 0;
};

template <class L>
std::vector<int> drain(L& q) {
    std::vector<int> out;
    while (!q.empty()) {
        out.push_back(q.front().id);
        q.pop_front();
    }
    return out;
}
}  // namespace

TEST_CASE("LinkedList starts empty") {
    team::LinkedList<Item> l;
    CHECK(l.isEmpty());
    CHECK(l.getNumberOfNodes() == 0);
    CHECK(l.getHeadPointer() == nullptr);
}

TEST_CASE("LinkedList keeps FIFO order") {
    team::LinkedList<Item> l;
    for (int i = 1; i <= 5; ++i) l.addTailPointer({i, i * 10});
    CHECK(l.getNumberOfNodes() == 5);
    for (int i = 1; i <= 5; ++i) {
        CHECK(l.front().id == i);
        l.pop_front();
    }
    CHECK(l.isEmpty());
    l.pop_front();  // popping an empty list does nothing
    CHECK(l.isEmpty());
}

TEST_CASE("LinkedList addHeadPointer puts the item first and counts it") {
    team::LinkedList<Item> l;
    l.addTailPointer({2, 0});
    l.addHeadPointer({1, 0});
    CHECK(l.getNumberOfNodes() == 2);
    CHECK(l.front().id == 1);
    l.pop_front();
    CHECK(l.front().id == 2);
}

TEST_CASE("front and get return references") {
    team::LinkedList<Item> l;
    auto* h = l.addTailPointer({1, 100});
    l.front().qty -= 30;
    CHECK(l.get(h).qty == 70);
    l.get(h).qty = 5;
    CHECK(l.front().qty == 5);
}

TEST_CASE("erase by handle") {
    team::LinkedList<Item> l;
    auto* a = l.addTailPointer({1, 0});
    auto* b = l.addTailPointer({2, 0});
    auto* c = l.addTailPointer({3, 0});

    SUBCASE("middle") {
        l.erase(b);
        CHECK(l.getNumberOfNodes() == 2);
        CHECK(a->getLink() == c);
        CHECK(c->getPrevLink() == a);
    }
    SUBCASE("head") {
        l.erase(a);
        CHECK(l.front().id == 2);
        CHECK(l.getHeadPointer()->getPrevLink() == nullptr);
    }
    SUBCASE("tail, then append still works") {
        l.erase(c);
        l.addTailPointer({4, 0});
        CHECK(b->getLink()->getData().id == 4);
    }
    SUBCASE("every node") {
        l.erase(b);
        l.erase(a);
        l.erase(c);
        CHECK(l.isEmpty());
        CHECK(l.getHeadPointer() == nullptr);
        l.addTailPointer({9, 0});  // the list is usable again after it empties
        CHECK(l.front().id == 9);
    }
}

TEST_CASE("TeamList matches the StlList interface and counts its work") {
    team::TeamList<Item> q;
    CHECK(q.empty());
    auto h1 = q.push_back({1, 10});
    auto h2 = q.push_back({2, 20});
    q.push_back({3, 30});
    CHECK(q.size() == 3);
    CHECK(q.get(h2).qty == 20);
    q.erase(h2);
    CHECK(q.size() == 2);
    CHECK(q.get(h1).id == 1);
    CHECK(q.memory_bytes() == sizeof(q) + 2 * sizeof(team::node<Item>));
#if KIT_COUNTERS_ENABLED
    CHECK(q.stats().allocations == 3);
    CHECK(q.stats().visits == 1);
#endif
    q.reset_stats();
    CHECK(q.stats().allocations == 0);
    CHECK(drain(q) == std::vector<int>{1, 3});
}

TEST_CASE("TeamList agrees with StlList on random pushes, pops and erases") {
    team::TeamList<Item> ours;
    team::StlList<Item> ref;
    std::vector<team::TeamList<Item>::Handle> ours_h;
    std::vector<team::StlList<Item>::Handle> ref_h;
    std::vector<bool> alive;
    std::mt19937 rng(42);
    int next_id = 0;

    for (int step = 0; step < 20000; ++step) {
        int op = static_cast<int>(rng() % 10);
        if (op < 5 || ref.empty()) {
            Item it{next_id++, static_cast<long long>(rng() % 1000)};
            ours_h.push_back(ours.push_back(it));
            ref_h.push_back(ref.push_back(it));
            alive.push_back(true);
        } else if (op < 7) {
            int id = ref.front().id;
            REQUIRE(ours.front().id == id);
            ours.pop_front();
            ref.pop_front();
            alive[static_cast<std::size_t>(id)] = false;
        } else {
            std::size_t k = rng() % alive.size();
            if (!alive[k]) continue;
            REQUIRE(ours.get(ours_h[k]).id == ref.get(ref_h[k]).id);
            ours.erase(ours_h[k]);
            ref.erase(ref_h[k]);
            alive[k] = false;
        }
        REQUIRE(ours.size() == ref.size());
    }
    CHECK(drain(ours) == drain(ref));
}

TEST_CASE("moving a LinkedList hands over its nodes") {
    team::LinkedList<Item> a;
    a.addTailPointer({1, 0});
    a.addTailPointer({2, 0});
    team::LinkedList<Item> b(std::move(a));
    CHECK(a.isEmpty());
    CHECK(a.getHeadPointer() == nullptr);
    CHECK(b.getNumberOfNodes() == 2);
    CHECK(b.front().id == 1);

    team::LinkedList<Item> c;
    c.addTailPointer({7, 0});
    c = std::move(b);
    CHECK(b.isEmpty());
    CHECK(c.getNumberOfNodes() == 2);
    CHECK(c.front().id == 1);
}
