
#include "lru.h"

void LRU::RecordAccess(int page) {
    auto it = positions.find(page);

    if (it != positions.end()) {
        pages.erase(it->second);
    }

    pages.push_front(page);
    positions[page] = pages.begin();
}

int LRU::Evict() {
    return pages.back();
}

void LRU::Remove(int page) {
    auto it = positions.find(page);

    if (it != positions.end()) {
        pages.erase(it->second);
        positions.erase(it);
    }
}

std::size_t LRU::Size() const {
    return pages.size();
}
