#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>
#include "kit/counters.h"

namespace team {

template <typename Key, typename Value, typename Compare = std::less<Key>>
class AVLTree {
public:
    struct Node {
        Key key;
        Value value;
        Node* left;
        Node* right;
        int height;

        // Constructs a leaf node with default-initialized value and height 1.
        explicit Node(const Key& k)
            : key(k), value(), left(nullptr), right(nullptr), height(1) {}

        // Constructs a leaf node with forwarded value payload and height 1.
        template <typename V>
        Node(const Key& k, V&& v)
            : key(k), value(std::forward<V>(v)), left(nullptr), right(nullptr), height(1) {}
    };

private:
    Node* root_ = nullptr;
    Node* leftmost_ = nullptr; // Cached minimum-key (best price) node for O(1) best()
    std::size_t size_ = 0;
    Compare comp_;
    mutable kit::Counters counters_{};

    // Returns the cached height of node n, or 0 if n is null.
    int node_height(Node* n) const {
        return n ? n->height : 0;
    }

    // Computes the balance factor (left subtree height minus right subtree height).
    int balance_factor(Node* n) const {
        return n ? node_height(n->left) - node_height(n->right) : 0;
    }

    // Recomputes and stores the height of node n from its children.
    void update_height(Node* n) {
        if (n) {
            n->height = 1 + std::max(node_height(n->left), node_height(n->right));
        }
    }

    // Performs a right rotation around y to resolve a left-heavy imbalance.
    Node* rotate_right(Node* y) {
        counters_.moves++;
        Node* x = y->left;
        Node* T2 = x->right;

        x->right = y;
        y->left = T2;

        update_height(y);
        update_height(x);
        return x;
    }

    // Performs a left rotation around x to resolve a right-heavy imbalance.
    Node* rotate_left(Node* x) {
        counters_.moves++;
        Node* y = x->right;
        Node* T2 = y->left;

        y->left = x;
        x->right = T2;

        update_height(x);
        update_height(y);
        return y;
    }

    // Restores AVL height balance at `node` using single or double rotations.
    Node* rebalance(Node* node) {
        update_height(node);
        int bf = balance_factor(node);

        if (bf > 1) {
            if (balance_factor(node->left) < 0) {
                node->left = rotate_left(node->left); // Left-Right case
            }
            return rotate_right(node); // Left-Left case
        }

        if (bf < -1) {
            if (balance_factor(node->right) > 0) {
                node->right = rotate_right(node->right); // Right-Left case
            }
            return rotate_left(node); // Right-Right case
        }

        return node;
    }

    // Walks down the left spine to locate the smallest node in a subtree.
    Node* min_value_node(Node* node) const {
        Node* current = node;
        while (current && current->left) {
            counters_.visits++;
            current = current->left;
        }
        return current;
    }

    // Detaches the minimum node from `node`'s subtree without deleting it, rebalancing on unwind.
    Node* detach_min(Node* node, Node*& detached) {
        counters_.visits++;
        if (!node->left) {
            detached = node;
            return node->right;
        }
        node->left = detach_min(node->left, detached);
        return rebalance(node);
    }

    // Recursively inserts a default-constructed value if `key` is absent, updating `leftmost_`.
    Node* insert_default(Node* node, const Key& key, Value*& out_ptr) {
        if (!node) {
            counters_.allocations++;
            size_++;
            Node* created = new Node(key);
            out_ptr = &created->value;
            if (!leftmost_ || comp_(key, leftmost_->key)) {
                leftmost_ = created;
            }
            return created;
        }

        counters_.visits++;
        counters_.comparisons++;
        if (comp_(key, node->key)) {
            node->left = insert_default(node->left, key, out_ptr);
        } else {
            counters_.comparisons++;
            if (comp_(node->key, key)) {
                node->right = insert_default(node->right, key, out_ptr);
            } else {
                out_ptr = &node->value;
                return node;
            }
        }

        return rebalance(node);
    }

    // Recursively inserts a forwarded value if `key` is absent, updating `leftmost_`.
    template <typename V>
    Node* insert_value(Node* node, const Key& key, V&& val, Value*& out_ptr) {
        if (!node) {
            counters_.allocations++;
            size_++;
            Node* created = new Node(key, std::forward<V>(val));
            out_ptr = &created->value;
            if (!leftmost_ || comp_(key, leftmost_->key)) {
                leftmost_ = created;
            }
            return created;
        }

        counters_.visits++;
        counters_.comparisons++;
        if (comp_(key, node->key)) {
            node->left = insert_value(node->left, key, std::forward<V>(val), out_ptr);
        } else {
            counters_.comparisons++;
            if (comp_(node->key, key)) {
                node->right = insert_value(node->right, key, std::forward<V>(val), out_ptr);
            } else {
                out_ptr = &node->value;
                return node;
            }
        }

        return rebalance(node);
    }

    // Recursively deletes `key` by relinking node pointers (never copying payloads) and rebalances.
    Node* remove_node(Node* node, const Key& key, bool& removed, bool& deleted_leftmost) {
        if (!node) return nullptr;

        counters_.visits++;
        counters_.comparisons++;
        if (comp_(key, node->key)) {
            node->left = remove_node(node->left, key, removed, deleted_leftmost);
        } else {
            counters_.comparisons++;
            if (comp_(node->key, key)) {
                node->right = remove_node(node->right, key, removed, deleted_leftmost);
            } else {
                removed = true;
                if (node == leftmost_) {
                    deleted_leftmost = true;
                }

                Node* replacement = nullptr;
                if (!node->left || !node->right) {
                    replacement = node->left ? node->left : node->right;
                } else {
                    // Relink in-order successor in place so other nodes' addresses remain stable
                    Node* successor = nullptr;
                    Node* new_right = detach_min(node->right, successor);
                    successor->left = node->left;
                    successor->right = new_right;
                    replacement = successor;
                }

                delete node;
                size_--;
                return replacement ? rebalance(replacement) : nullptr;
            }
        }

        return rebalance(node);
    }

    // Performs a bounded in-order traversal up to `limit` elements for BOOK [depth].
    template <typename Func>
    void in_order_limit(Node* node, std::size_t limit, std::size_t& count, Func&& fn) const {
        if (!node || count >= limit) return;

        counters_.visits++;
        in_order_limit(node->left, limit, count, fn);

        if (count < limit) {
            fn(node->key, node->value);
            count++;
            in_order_limit(node->right, limit, count, fn);
        }
    }

    // Recursively checks BST order, cached heights, AVL balance factors, and node count.
    bool validate_node(Node* node, const Key* min_key, const Key* max_key, std::size_t& counted) const {
        if (!node) return true;

        if (min_key && !comp_(*min_key, node->key)) return false;
        if (max_key && !comp_(node->key, *max_key)) return false;

        int lh = node_height(node->left);
        int rh = node_height(node->right);
        if (node->height != 1 + std::max(lh, rh)) return false;
        if (std::abs(lh - rh) > 1) return false;

        counted++;
        return validate_node(node->left, min_key, &node->key, counted) &&
               validate_node(node->right, &node->key, max_key, counted);
    }

    // Post-order recursive helper that frees all allocated nodes.
    void destroy_tree(Node* node) {
        if (!node) return;
        destroy_tree(node->left);
        destroy_tree(node->right);
        delete node;
    }

    // Deep-copies a subtree recursively while preserving node heights.
    Node* clone_tree(Node* other) {
        if (!other) return nullptr;
        counters_.allocations++;
        Node* copy = new Node(other->key, other->value);
        copy->height = other->height;
        copy->left = clone_tree(other->left);
        copy->right = clone_tree(other->right);
        return copy;
    }

public:
    // Constructs an empty AVL tree with its own initialized instrumentation counters.
    AVLTree() = default;

    // Destructor that frees all nodes to prevent memory leaks.
    ~AVLTree() {
        destroy_tree(root_);
    }

    // Copy constructor performing a deep copy and updating `leftmost_`.
    AVLTree(const AVLTree& other)
        : size_(other.size_), comp_(other.comp_), counters_(other.counters_) {
        root_ = clone_tree(other.root_);
        leftmost_ = min_value_node(root_);
    }

    // Copy assignment operator freeing existing nodes before deep-copying `other`.
    AVLTree& operator=(const AVLTree& other) {
        if (this != &other) {
            destroy_tree(root_);
            size_ = other.size_;
            comp_ = other.comp_;
            counters_ = other.counters_;
            root_ = clone_tree(other.root_);
            leftmost_ = min_value_node(root_);
        }
        return *this;
    }

    // Move constructor transferring ownership of `root_` and `leftmost_` in O(1) time.
    AVLTree(AVLTree&& other) noexcept
        : root_(other.root_), leftmost_(other.leftmost_), size_(other.size_),
          comp_(std::move(other.comp_)), counters_(other.counters_) {
        other.root_ = nullptr;
        other.leftmost_ = nullptr;
        other.size_ = 0;
    }

    // Move assignment operator freeing current nodes and taking ownership from `other`.
    AVLTree& operator=(AVLTree&& other) noexcept {
        if (this != &other) {
            destroy_tree(root_);
            root_ = other.root_;
            leftmost_ = other.leftmost_;
            size_ = other.size_;
            comp_ = std::move(other.comp_);
            counters_ = other.counters_;
            other.root_ = nullptr;
            other.leftmost_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    // Returns a reference to the value at `key`, inserting a default-constructed value if absent.
    Value& get_or_insert(const Key& key) {
        Value* result = nullptr;
        root_ = insert_default(root_, key, result);
        return *result;
    }

    // Inserts `default_val` at `key` if absent, or returns a pointer to the existing value.
    template <typename V>
    Value* get_or_insert(const Key& key, V&& default_val) {
        Value* result = nullptr;
        root_ = insert_value(root_, key, std::forward<V>(default_val), result);
        return result;
    }

    // Searches for `key` and returns a mutable pointer to its value, or nullptr if not found.
    Value* find(const Key& key) {
        Node* curr = root_;
        while (curr) {
            counters_.visits++;
            counters_.comparisons++;
            if (comp_(key, curr->key)) {
                curr = curr->left;
            } else {
                counters_.comparisons++;
                if (comp_(curr->key, key)) {
                    curr = curr->right;
                } else {
                    return &curr->value;
                }
            }
        }
        return nullptr;
    }

    // Const overload of find() returning a read-only pointer to the value, or nullptr.
    const Value* find(const Key& key) const {
        return const_cast<AVLTree*>(this)->find(key);
    }

    // Returns pointers to the cached best-price key and value in O(1) time.
    std::pair<const Key*, Value*> best() {
        if (!leftmost_) return {nullptr, nullptr};
        counters_.visits++;
        return {&leftmost_->key, &leftmost_->value};
    }

    // Deletes `key` from the tree and updates `leftmost_` if the minimum node was removed.
    bool erase(const Key& key) {
        bool removed = false;
        bool deleted_leftmost = false;
        root_ = remove_node(root_, key, removed, deleted_leftmost);
        if (deleted_leftmost) {
            leftmost_ = min_value_node(root_);
        }
        return removed;
    }

    // Traverses the top `depth` price levels in sorted order, invoking `fn(key, value)` on each.
    template <typename Func>
    void traverse_top_n(std::size_t depth, Func&& fn) const {
        std::size_t count = 0;
        in_order_limit(root_, depth, count, std::forward<Func>(fn));
    }

    // Verifies all AVL invariants (BST order, heights, balance factors, size, and leftmost_).
    bool validate() const {
        std::size_t counted = 0;
        if (!validate_node(root_, nullptr, nullptr, counted)) return false;
        if (counted != size_) return false;
        if (size_ == 0) return leftmost_ == nullptr;
        Node* expected_min = root_;
        while (expected_min && expected_min->left) {
            expected_min = expected_min->left;
        }
        return leftmost_ == expected_min;
    }

    // Returns true if the tree contains no price levels.
    bool empty() const { return size_ == 0; }

    // Returns the number of active nodes (price levels) in the tree.
    std::size_t size() const { return size_; }

    // Returns the height of the root node (0 if the tree is empty).
    int height() const { return node_height(root_); }

    // Returns a read-only reference to the tree's internal instrumentation counters.
    const kit::Counters& stats() const { return counters_; }

    // Resets all internal instrumentation counters to zero.
    void reset_stats() { counters_.reset(); }

    // Returns the total memory footprint in bytes for M5 benchmarks.
    std::size_t memory_bytes() const {
        return sizeof(*this) + size_ * sizeof(Node);
    }
};

} // namespace team
