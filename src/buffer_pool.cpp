
#include "buffer_pool.h"
#include <stdexcept>

BufferPool::BufferPool(int frames, Policy& replacementPolicy)
    : capacity(frames), policy(replacementPolicy) {
    if (frames <= 0) {
        throw std::invalid_argument("Frames must be positive");
    }
}

void BufferPool::Access(int page, char operation) {

    policy.PrepareAccess(page);
    auto it = residentPages.find(page);

    // Page hit
    if (it != residentPages.end()) {
        stats.hits++;

        if (operation == 'W') {
            it->second = true;
        }

        policy.RecordAccess(page);
        return;
    }

    // Page miss
    stats.misses++;

    // Buffer pool is full
    if (residentPages.size() == capacity) {

        int victim = policy.Evict();

        if (residentPages.at(victim)) {
            stats.writebacks++;
        }

        residentPages.erase(victim);
        policy.Remove(victim);

        stats.evictions++;
    }

    // Load the requested page
    residentPages[page] = (operation == 'W');

    policy.RecordAccess(page);
}

Statistics BufferPool::GetStats() const {
    return stats;
}

double BufferPool::HitRatio() const {
    int total = stats.hits + stats.misses;

    if (total == 0) {
        return 0.0;
    }

    return static_cast<double>(stats.hits) / total;
}
