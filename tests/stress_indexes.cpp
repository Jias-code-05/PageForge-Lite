// Randomised check of both indexes against std::set; also checks leaf chain via Range.
#include <cassert>
#include <cstdio>
#include <random>
#include <set>
#include "../include/bplus_tree.h"
#include "../include/extendible_hash.h"
int main() {
    std::mt19937_64 rng(42);
    long acc = 0;
    AccessFn a = [&](int, bool) { ++acc; };
    ExtendibleHash h(a); BPlusTree t(a);
    std::set<long long> ref;
    for (int i = 0; i < 200000; ++i) {
        long long k = (long long)(rng() % 5000) - 200;      // includes negatives
        int op = rng() % 4;
        if (op == 0 || op == 1) { h.Insert(k); t.Insert(k); ref.insert(k); }
        else if (op == 2) { assert(h.Delete(k) == (ref.count(k) > 0)); 
                            assert(t.Delete(k) == (ref.count(k) > 0)); ref.erase(k); }
        else { bool e = ref.count(k) > 0; assert(h.Get(k) == e); assert(t.Get(k) == e); }
        if (i % 997 == 0) {
            long long lo = (long long)(rng() % 5000) - 200, hi = lo + rng() % 600;
            long expect = 0; for (auto it = ref.lower_bound(lo); it != ref.end() && *it <= hi; ++it) ++expect;
            assert(t.Range(lo, hi) == expect);
        }
    }
    std::printf("stress OK: %zu keys, btree height %d, hash depth %d\n", ref.size(), t.height(), h.global_depth());
}