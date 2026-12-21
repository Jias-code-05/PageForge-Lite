// ./index_sim <ops_file> <hash|btree> <frames> <policy> [--dump]
#include <cstdio>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

#include "buffer_pool.h"
#include "bplus_tree.h"
#include "clock.h"
#include "extendible_hash.h"
#include "lru.h"

#include "lru2.h"
#include "arc.h"

int main(int argc, char* argv[]) {
    if (argc < 5) {
        std::cerr << "Usage: index_sim <ops_file> <hash|btree> <frames> <policy> [--dump]\n";
        return 1;
    }
    std::string opsPath = argv[1], kind = argv[2], policyName = argv[4];
    int frames = std::stoi(argv[3]);
    bool dump = argc > 5 && std::string(argv[5]) == "--dump";

    if (kind != "hash" && kind != "btree") {
        std::cerr << "Index must be hash or btree\n";
        return 1;
    }

    // Select the replacement policy.
    std::unique_ptr<Policy> policy;

    if (policyName == "lru") {
        policy = std::make_unique<LRU>();
    }
    else if (policyName == "clock") {
        policy = std::make_unique<Clock>(frames);
    }
    else if (policyName == "lru2") {
        policy = std::make_unique<LRU2>();
    }
    else if (policyName == "arc") {
        policy = std::make_unique<ARC>(frames);
    }
    else {
        std::cerr << "Invalid replacement policy\n";
        return 1;
    }

    std::ifstream in(opsPath);
    if (!in.is_open()) {
        std::cerr << "Unable to open ops file\n";
        return 1;
    }

    BufferPool pool(frames, *policy);
    long accesses = 0;
    AccessFn access = [&](int page, bool write) {
        ++accesses;
        if (dump) std::printf("%d %c\n", page, write ? 'W' : 'R');
        pool.Access(page, write ? 'W' : 'R');
    };

    ExtendibleHash hash(access);
    BPlusTree tree(access);
    bool isHash = (kind == "hash");

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        char op;
        long long a, b = 0;
        if (!(ss >> op >> a)) continue;
        switch (op) {
            case 'I': isHash ? hash.Insert(a) : tree.Insert(a); break;
            case 'G': isHash ? (void)hash.Get(a) : (void)tree.Get(a); break;
            case 'D': isHash ? (void)hash.Delete(a) : (void)tree.Delete(a); break;
            case 'S':
                if (!(ss >> b)) break;
                if (isHash) { std::cerr << "Range scan not supported by hash\n"; return 1; }
                tree.Range(a, b);
                break;
            default: break;
        }
    }

    if (isHash)
        std::printf("hash,%d,%zu,%ld,%ld,%ld,%ld\n", hash.global_depth(), hash.buckets(),
                    hash.splits(), hash.doublings(), hash.gets_found(), accesses);
    else
        std::printf("btree,%d,%zu,%ld,%ld,%ld,%ld,%ld\n", tree.height(), tree.nodes(),
                    tree.leaf_splits(), tree.internal_splits(), tree.gets_found(),
                    tree.range_keys(), accesses);

    Statistics s = pool.GetStats();
    std::printf("%s,%d,%d,%d,%d,%d,%.4f\n", policyName.c_str(), frames, s.hits, s.misses,
                s.evictions, s.writebacks, pool.HitRatio());
    return 0;
}