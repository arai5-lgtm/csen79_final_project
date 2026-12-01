// Tests for the hand-built growable array (Vector.hpp) that stores the trade log and each
// trader's history.
#include <string>

#include "doctest/doctest.h"
#include "team/Vector.hpp"

TEST_CASE("Vector starts empty") {
    team::Vector<int> v;
    CHECK(v.empty());
    CHECK(v.size() == 0);
    CHECK(v.capacity() >= 1);
    CHECK(v.validate());
}

TEST_CASE("Vector with one element, popped, then reused") {
    team::Vector<int> v;
    v.push_back(7);
    CHECK(v.size() == 1);
    CHECK(v[0] == 7);
    CHECK(v.back() == 7);
    CHECK(v.validate());

    v.pop_back();
    CHECK(v.empty());
    CHECK(v.validate());

    v.pop_back();  // popping an empty vector does nothing
    CHECK(v.empty());

    v.push_back(9);
    CHECK(v.size() == 1);
    CHECK(v.back() == 9);
}

TEST_CASE("Vector grows by doubling and keeps every element in order") {
    team::Vector<int> v;
    for (int i = 0; i < 1000; ++i) {
        v.push_back(i);
        REQUIRE(v.validate());
    }
    CHECK(v.size() == 1000);
    CHECK(v.capacity() == 1024);
    for (int i = 0; i < 1000; ++i) REQUIRE(v[i] == i);
    CHECK(v.back() == 999);
    // 1 -> 2 -> 4 -> ... -> 1024 is 10 doublings, plus the first allocation.
    CHECK(v.stats().extra.at("resizes") == 10);
    CHECK(v.stats().allocations == 11);
}

TEST_CASE("Vector keeps duplicate values") {
    team::Vector<std::string> v;
    v.push_back("FILL");
    v.push_back("FILL");
    v.push_back("FILL");
    CHECK(v.size() == 3);
    CHECK(v[0] == v[2]);
}

TEST_CASE("Vector clear empties it and it can be reused") {
    team::Vector<int> v;
    for (int i = 0; i < 10; ++i) v.push_back(i);
    std::size_t cap = v.capacity();
    v.clear();
    CHECK(v.empty());
    CHECK(v.capacity() == cap);
    v.push_back(42);
    CHECK(v.size() == 1);
    CHECK(v[0] == 42);
    CHECK(v.validate());
}

TEST_CASE("Vector copies are independent") {
    team::Vector<int> a;
    for (int i = 0; i < 5; ++i) a.push_back(i);

    team::Vector<int> b(a);
    b[0] = 100;
    b.push_back(5);
    CHECK(a[0] == 0);
    CHECK(a.size() == 5);
    CHECK(b.size() == 6);

    team::Vector<int> c;
    c.push_back(-1);
    c = a;
    c[1] = 200;
    CHECK(a[1] == 1);
    CHECK(c.size() == 5);

    team::Vector<int>& same = c;
    c = same;  // self-assignment leaves it unchanged
    CHECK(c.size() == 5);
    CHECK(c[1] == 200);
}

TEST_CASE("Vector counts element moves when it grows, and resets") {
    team::Vector<int> v;
    for (int i = 0; i < 4; ++i) v.push_back(i);
    // Growing 1->2 moves 1, 2->4 moves 2.
    CHECK(v.stats().moves == 3);
    v.reset_stats();
    CHECK(v.stats().moves == 0);
    CHECK(v.stats().allocations == 0);
}
