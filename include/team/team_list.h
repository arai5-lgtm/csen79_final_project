#pragma once

// Adapter that gives Arvin's LinkedList (linked_listNew.hpp) the same interface as StlList,
// plus the kit counters, so OrderBook can use it as the FIFO queue at each price.

#include <cstddef>

#include "kit/counters.h"
#include "team/linked_listNew.hpp"

namespace team {

template <typename T>
class TeamList {
public:
    // Points at one node. Stays valid until that node is erased.
    using Handle = node<T>*;

    // Adds value at the back and returns a handle to its node.
    Handle push_back(const T& value) {
        KIT_COUNT(stats_, allocations);
        return list_.addTailPointer(value);
    }

    // The element at h.
    T& get(Handle h) { return list_.get(h); }

    // Oldest element.
    T& front() { return list_.front(); }

    // Removes the oldest element.
    void pop_front() { list_.pop_front(); }

    // Unlinks the node at h in O(1) using its prev and next links.
    void erase(Handle h) {
        KIT_COUNT(stats_, visits);
        list_.erase(h);
    }

    bool empty() const { return list_.isEmpty(); }
    std::size_t size() const { return list_.getNumberOfNodes(); }

    const kit::Counters& stats() const { return stats_; }
    void reset_stats() { stats_.reset(); }

    // The object plus one node (value, next and prev links) per element.
    std::size_t memory_bytes() const { return sizeof(*this) + size() * sizeof(node<T>); }

private:
    LinkedList<T> list_;
    kit::Counters stats_;
};

}  // namespace team
