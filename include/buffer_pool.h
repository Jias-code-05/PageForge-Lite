
#ifndef BUFFER_POOL_H
#define BUFFER_POOL_H

#include "policy.h"
#include <unordered_map>

struct Statistics {
    int hits = 0;
    int misses = 0;
    int evictions = 0;
    int writebacks = 0;
};

class BufferPool {
private:
    int capacity;
    Policy& policy;

    std::unordered_map<int, bool> residentPages;

    Statistics stats;

public:
    BufferPool(int frames, Policy& replacementPolicy);

    void Access(int page, char operation);

    Statistics GetStats() const;
    double HitRatio() const;
};

#endif
