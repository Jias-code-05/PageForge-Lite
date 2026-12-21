// Extendible hash index (Part 3). Bucket = 4 keys, hash(k) = k, low global_depth bits.
// Directory is page 0, initial buckets are pages 1 and 2, next new page id is 3.
#pragma once
#include <cstdint>
#include <map>
#include <vector>
#include <algorithm>
#include "page_access.h"

class ExtendibleHash {
public:
    static constexpr size_t kBucketSize = 4;

    explicit ExtendibleHash(AccessFn access) : access_(std::move(access)) {
        global_depth_ = 1;
        buckets_[1] = Bucket{1, {}};
        buckets_[2] = Bucket{1, {}};
        dir_ = {1, 2};
        next_page_ = 3;
    }

    bool Get(int64_t key) {
        access_(0, false);                       // R directory
        int b = dir_[Slot(key)];
        access_(b, false);                       // R bucket
        const auto& ks = buckets_[b].keys;
        bool found = std::find(ks.begin(), ks.end(), key) != ks.end();
        if (found) ++gets_found_;
        return found;
    }

    void Insert(int64_t key) {
        while (true) {
            access_(0, false);                   // R directory
            int b = dir_[Slot(key)];
            Bucket& bk = buckets_[b];
            if (std::find(bk.keys.begin(), bk.keys.end(), key) != bk.keys.end()) {
                access_(b, true);                // duplicate: W bucket, stop
                return;
            }
            if (bk.keys.size() < kBucketSize) {
                bk.keys.push_back(key);
                access_(b, true);                // room: W bucket, stop
                return;
            }
            Split(b);                            // full: split, retry from R directory
        }
    }

    bool Delete(int64_t key) {
        access_(0, false);                       // R directory
        int b = dir_[Slot(key)];
        auto& ks = buckets_[b].keys;
        auto it = std::find(ks.begin(), ks.end(), key);
        if (it == ks.end()) { access_(b, false); return false; }   // not found: R bucket
        ks.erase(it);
        access_(b, true);                        // found: W bucket
        return true;
    }

    int global_depth() const { return global_depth_; }
    size_t buckets() const { return buckets_.size(); }
    long splits() const { return splits_; }
    long doublings() const { return doublings_; }
    long gets_found() const { return gets_found_; }

private:
    struct Bucket { int local_depth; std::vector<int64_t> keys; };

    size_t Slot(int64_t key) const {
        return static_cast<uint64_t>(key) & ((uint64_t(1) << global_depth_) - 1);
    }

    void Split(int b) {
        ++splits_;
        if (buckets_[b].local_depth == global_depth_) {      // double directory first
            size_t n = dir_.size();
            dir_.resize(2 * n);
            for (size_t i = 0; i < n; ++i) dir_[n + i] = dir_[i];
            ++global_depth_;
            ++doublings_;
        }
        int ld = buckets_[b].local_depth;
        int nb = next_page_++;
        Bucket fresh{ld + 1, {}};
        std::vector<int64_t> keep;
        for (int64_t k : buckets_[b].keys)
            ((static_cast<uint64_t>(k) >> ld) & 1 ? fresh.keys : keep).push_back(k);
        buckets_[b].keys = std::move(keep);
        buckets_[b].local_depth = ld + 1;
        buckets_[nb] = std::move(fresh);
        for (size_t i = 0; i < dir_.size(); ++i)
            if (dir_[i] == b && ((i >> ld) & 1)) dir_[i] = nb;
        access_(b, true);                        // W old bucket
        access_(nb, true);                       // W new bucket
        access_(0, true);                        // W directory
    }

    AccessFn access_;
    int global_depth_;
    std::vector<int> dir_;                       // slot -> bucket page id
    std::map<int, Bucket> buckets_;              // page id -> bucket
    int next_page_;
    long splits_ = 0, doublings_ = 0, gets_found_ = 0;
};