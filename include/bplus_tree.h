// B+tree index (Part 4). Node holds at most 4 keys; child = count of keys <= k.
// Root starts as an empty leaf on page 1; next new page id is 2. Lazy delete.
#pragma once
#include <cstdint>
#include <map>
#include <vector>
#include <algorithm>
#include "page_access.h"

class BPlusTree {
public:
    static constexpr size_t kMaxKeys = 4;

    explicit BPlusTree(AccessFn access) : access_(std::move(access)) {
        nodes_[1] = Node{true, {}, {}, -1};
        root_ = 1;
        next_page_ = 2;
        height_ = 1;
    }

    bool Get(int64_t key) {
        int leaf = Descend(key, nullptr);
        access_(leaf, false);                    // R the leaf (internals read in Descend)
        const auto& ks = nodes_[leaf].keys;
        bool found = std::binary_search(ks.begin(), ks.end(), key);
        if (found) ++gets_found_;
        return found;
    }

    void Insert(int64_t key) {
        std::vector<std::pair<int, size_t>> path;      // (internal node, child index)
        int leaf = Descend(key, &path);
        Node& lf = nodes_[leaf];
        auto it = std::lower_bound(lf.keys.begin(), lf.keys.end(), key);
        bool exists = (it != lf.keys.end() && *it == key);
        if (!exists) lf.keys.insert(it, key);
        access_(leaf, true);                     // W leaf
        if (exists || lf.keys.size() <= kMaxKeys) return;

        // leaf split: left keeps 3, right takes last 2, first key of right copied up
        ++leaf_splits_;
        int right = next_page_++;
        Node rn{true, {lf.keys.begin() + 3, lf.keys.end()}, {}, lf.next};
        lf.keys.resize(3);
        lf.next = right;
        int64_t sep = rn.keys.front();
        nodes_[right] = std::move(rn);
        access_(right, true);                    // W new leaf
        int left = leaf;

        while (true) {
            if (path.empty()) {                  // root split: new root with one key
                int nr = next_page_++;
                nodes_[nr] = Node{false, {sep}, {left, right}, -1};
                root_ = nr;
                ++height_;
                access_(nr, true);               // W new root
                return;
            }
            auto [pid, idx] = path.back();
            path.pop_back();
            Node& p = nodes_[pid];
            p.keys.insert(p.keys.begin() + idx, sep);
            p.children.insert(p.children.begin() + idx + 1, right);
            access_(pid, true);                  // W parent
            if (p.keys.size() <= kMaxKeys) return;

            // internal split: left keeps 2 keys, middle moves up, right takes last 2
            ++internal_splits_;
            int nn = next_page_++;
            Node n{false, {p.keys.begin() + 3, p.keys.end()},
                          {p.children.begin() + 3, p.children.end()}, -1};
            int64_t mid = p.keys[2];
            p.keys.resize(2);
            p.children.resize(3);
            nodes_[nn] = std::move(n);
            access_(nn, true);                   // W new node
            sep = mid; left = pid; right = nn;
        }
    }

    bool Delete(int64_t key) {                   // lazy: no borrowing or merging
        int leaf = Descend(key, nullptr);
        auto& ks = nodes_[leaf].keys;
        auto it = std::lower_bound(ks.begin(), ks.end(), key);
        if (it == ks.end() || *it != key) { access_(leaf, false); return false; }
        ks.erase(it);
        access_(leaf, true);
        return true;
    }

    // Count keys in [lo, hi] following the leaf chain; returns the count.
    long Range(int64_t lo, int64_t hi) {
        int leaf = Descend(lo, nullptr);
        access_(leaf, false);                    // R first leaf
        long count = 0;
        while (true) {
            const Node& n = nodes_[leaf];
            for (int64_t k : n.keys) {
                if (k < lo) continue;
                if (k > hi) { range_keys_ += count; return count; }
                ++count;
            }
            if (n.next < 0) break;
            leaf = n.next;
            access_(leaf, false);                // R next leaf
        }
        range_keys_ += count;
        return count;
    }

    int height() const { return height_; }
    size_t nodes() const { return nodes_.size(); }
    long leaf_splits() const { return leaf_splits_; }
    long internal_splits() const { return internal_splits_; }
    long gets_found() const { return gets_found_; }
    long range_keys() const { return range_keys_; }

private:
    struct Node {
        bool leaf;
        std::vector<int64_t> keys;
        std::vector<int> children;               // internal only
        int next;                                // leaf only, -1 = none
    };

    // R every internal node from the root; returns the leaf id (leaf NOT accessed here).
    int Descend(int64_t key, std::vector<std::pair<int, size_t>>* path) {
        int cur = root_;
        while (!nodes_[cur].leaf) {
            access_(cur, false);
            const Node& n = nodes_[cur];
            size_t idx = std::upper_bound(n.keys.begin(), n.keys.end(), key) - n.keys.begin();
            if (path) path->push_back({cur, idx});
            cur = n.children[idx];
        }
        return cur;
    }

    AccessFn access_;
    std::map<int, Node> nodes_;
    int root_, next_page_, height_;
    long leaf_splits_ = 0, internal_splits_ = 0, gets_found_ = 0, range_keys_ = 0;
};