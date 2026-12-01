// Tests for the hand-built AVL tree (AVLTree.hpp) that stores the price levels on each side
// of the book. validate() checks BST order, heights, balance, size and the cached best node.
#include <cmath>
#include <functional>
#include <map>
#include <random>
#include <vector>

#include "doctest/doctest.h"
#include "team/AVLTree.hpp"

namespace {
template <class T>
std::vector<int> keys_in_order(const T& t, std::size_t n) {
    std::vector<int> out;
    t.traverse_top_n(n, [&](const int& k, const int&) { out.push_back(k); });
    return out;
}
}  // namespace

TEST_CASE("AVLTree starts empty") {
    team::AVLTree<int, int> t;
    CHECK(t.empty());
    CHECK(t.size() == 0);
    CHECK(t.height() == 0);
    CHECK(t.find(5) == nullptr);
    CHECK(t.best().first == nullptr);
    CHECK_FALSE(t.erase(5));
    CHECK(t.validate());
}

TEST_CASE("AVLTree with one element, removed, then reused") {
    team::AVLTree<int, int> t;
    *t.get_or_insert(10) = 7;
    CHECK(t.size() == 1);
    REQUIRE(t.find(10) != nullptr);
    CHECK(*t.find(10) == 7);
    CHECK(*t.best().first == 10);
    CHECK(t.validate());

    CHECK(t.erase(10));
    CHECK(t.empty());
    CHECK(t.best().first == nullptr);
    CHECK(t.validate());

    *t.get_or_insert(3) = 1;
    CHECK(t.size() == 1);
    CHECK(*t.best().first == 3);
    CHECK(t.validate());
}

TEST_CASE("AVLTree get_or_insert on a duplicate key returns the same value") {
    team::AVLTree<int, int> t;
    int* a = t.get_or_insert(42);
    *a = 5;
    int* b = t.get_or_insert(42);
    CHECK(a == b);
    CHECK(*b == 5);
    CHECK(t.size() == 1);
    int* c = t.get_or_insert(42, 99);  // existing key keeps its value
    CHECK(*c == 5);
    CHECK(t.validate());
}

TEST_CASE("AVLTree stays balanced on sorted inserts") {
    SUBCASE("ascending") {
        team::AVLTree<int, int> t;
        for (int i = 1; i <= 1000; ++i) {
            t.get_or_insert(i);
            REQUIRE(t.validate());
        }
        CHECK(t.size() == 1000);
        CHECK(t.height() <= 1.45 * std::log2(1000 + 2));
        CHECK(*t.best().first == 1);
    }
    SUBCASE("descending") {
        team::AVLTree<int, int> t;
        for (int i = 1000; i >= 1; --i) {
            t.get_or_insert(i);
            REQUIRE(t.validate());
        }
        CHECK(t.height() <= 1.45 * std::log2(1000 + 2));
        CHECK(*t.best().first == 1);
    }
}

TEST_CASE("AVLTree erases the first, a middle, the last and the only key") {
    team::AVLTree<int, int> t;
    for (int k : {50, 20, 80, 10, 30, 70, 90}) t.get_or_insert(k);

    CHECK(t.erase(10));  // the best (first) key
    CHECK(*t.best().first == 20);
    CHECK(t.validate());

    CHECK(t.erase(50));  // the root, which has two children
    CHECK(t.find(50) == nullptr);
    CHECK(t.validate());

    CHECK(t.erase(90));  // the last key
    CHECK_FALSE(t.erase(90));
    CHECK(t.validate());
    CHECK(keys_in_order(t, 10) == std::vector<int>{20, 30, 70, 80});

    for (int k : {20, 30, 70}) CHECK(t.erase(k));
    CHECK(t.size() == 1);
    CHECK(t.erase(80));  // the only key
    CHECK(t.empty());
    CHECK(t.validate());
}

TEST_CASE("AVLTree traverse_top_n visits keys in sorted order and stops at depth") {
    team::AVLTree<int, int> t;
    for (int k : {5, 1, 9, 3, 7}) t.get_or_insert(k);
    CHECK(keys_in_order(t, 3) == std::vector<int>{1, 3, 5});
    CHECK(keys_in_order(t, 10) == std::vector<int>{1, 3, 5, 7, 9});
    CHECK(keys_in_order(t, 0).empty());
}

TEST_CASE("AVLTree with std::greater puts the highest key first (bid side)") {
    team::AVLTree<int, int, std::greater<int>> t;
    for (int k : {100, 105, 98, 103}) t.get_or_insert(k);
    CHECK(*t.best().first == 105);
    t.erase(105);
    CHECK(*t.best().first == 103);
    CHECK(t.validate());
}

TEST_CASE("AVLTree agrees with std::map on random inserts and erases") {
    team::AVLTree<int, int> t;
    std::map<int, int> ref;
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> key(0, 300), op(0, 2);
    for (int step = 0; step < 5000; ++step) {
        int k = key(rng);
        if (op(rng) < 2) {
            *t.get_or_insert(k) = step;
            ref[k] = step;
        } else {
            CHECK(t.erase(k) == (ref.erase(k) == 1));
        }
        REQUIRE(t.validate());
        REQUIRE(t.size() == ref.size());
        if (!ref.empty()) {
            REQUIRE(*t.best().first == ref.begin()->first);
        }
    }
    for (const auto& [k, v] : ref) {
        REQUIRE(t.find(k) != nullptr);
        CHECK(*t.find(k) == v);
    }
}

TEST_CASE("AVLTree counts its work and resets the counters") {
    team::AVLTree<int, int> t;
    for (int i = 0; i < 100; ++i) t.get_or_insert(i);
    t.reset_stats();
    t.find(57);
    CHECK(t.stats().comparisons > 0);
    CHECK(t.stats().visits > 0);
    CHECK(t.stats().comparisons <= 2 * (t.height() + 1));
    t.reset_stats();
    CHECK(t.stats().comparisons == 0);
    CHECK(t.stats().visits == 0);
}

TEST_CASE("AVLTree copies are deep and moves hand over the nodes") {
    team::AVLTree<int, int> a;
    for (int k : {4, 2, 6}) *a.get_or_insert(k) = k * 10;

    team::AVLTree<int, int> b(a);
    *b.get_or_insert(2) = -1;
    b.erase(6);
    CHECK(*a.find(2) == 20);
    CHECK(a.find(6) != nullptr);
    CHECK(a.validate());
    CHECK(b.validate());

    team::AVLTree<int, int> c(std::move(a));
    CHECK(c.size() == 3);
    CHECK(a.empty());
    CHECK(c.validate());
    CHECK(a.validate());
}
