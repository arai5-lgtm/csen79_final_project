#pragma once

// std::list wrapper for the FIFO queue of resting orders at one price.
// Used by --impl=alt, and by --impl=main until the hand-built linked list is merged.
// The hand-built list must provide the same interface.

#include <cstddef>
#include <iterator>
#include <list>

#include "kit/counters.h"

namespace team {

template <typename T>
class StlList {
public:
    // Points at one element. Stays valid until that element is erased.
    using Handle = typename std::list<T>::iterator;

    // Adds value at the back and returns a handle to it.
    Handle push_back(const T& value) {
        KIT_COUNT(stats_, allocations);
        items_.push_back(value);
        return std::prev(items_.end());
    }

    // The element at h.
    T& get(Handle h) { return *h; }

    // Oldest element.
    T& front() { return items_.front(); }

    // Removes the oldest element.
    void pop_front() { items_.pop_front(); }

    // Removes the element at h in O(1).
    void erase(Handle h) {
        KIT_COUNT(stats_, visits);
        items_.erase(h);
    }

    bool empty() const { return items_.empty(); }
    std::size_t size() const { return items_.size(); }

    const kit::Counters& stats() const { return stats_; }
    void reset_stats() { stats_.reset(); }

    // Estimated bytes: the object plus one node (two links and the value) per element.
    std::size_t memory_bytes() const {
        return sizeof(*this) + items_.size() * (2 * sizeof(void*) + sizeof(T));
    }

private:
    std::list<T> items_;
    kit::Counters stats_;
};

}  // namespace team
