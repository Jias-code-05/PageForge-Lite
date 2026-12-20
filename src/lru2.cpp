#include "lru2.h"

#include <iterator>
#include <stdexcept>

void LRU2::RecordAccess(int page) {
    const std::size_t now = accessTime++;

    auto it = history.find(page);
    if (it == history.end()) {
        history.emplace(page, AccessHistory{now, now, 1});
        return;
    }

    AccessHistory& entry = it->second;
    entry.secondMostRecent = entry.mostRecent;
    entry.mostRecent = now;

    if (entry.accessCount < 2) {
        ++entry.accessCount;
    }
}

int LRU2::Evict() {
    if (history.empty()) {
        throw std::logic_error("No page to evict");
    }

    auto victim = history.begin();

    for (auto it = std::next(history.begin()); it != history.end(); ++it) {
        const AccessHistory& candidate = it->second;
        const AccessHistory& current = victim->second;

        if (candidate.accessCount < current.accessCount ||
            (candidate.accessCount == current.accessCount &&
             (candidate.accessCount < 2
                  ? candidate.mostRecent < current.mostRecent
                  : candidate.secondMostRecent < current.secondMostRecent))) {
            victim = it;
        }
    }

    return victim->first;
}

void LRU2::Remove(int page) {
    history.erase(page);
}

std::size_t LRU2::Size() const {
    return history.size();
}