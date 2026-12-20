 #include "arc.h"

#include <algorithm>
#include <stdexcept>

ARC::ARC(int capacity)
    : capacity(capacity) {
    if (capacity <= 0) {
        throw std::invalid_argument("ARC capacity must be positive");
    }
}

bool ARC::Contains(const std::list<int>& pages, int page) const {
    return std::find(pages.begin(), pages.end(), page) != pages.end();
}

void ARC::TrimGhostLists() {
    const std::size_t t1B1Size = t1.size() + b1.size();
    const std::size_t totalSize = t1.size() + t2.size() + b1.size() + b2.size();

    if (t1B1Size == capacity) {
        if (t1.size() < capacity && !b1.empty()) {
            b1.pop_back();
        }
    } else if (t1B1Size < capacity && totalSize == 2 * capacity) {
        if (!b2.empty()) {
            b2.pop_back();
        }
    }
}

void ARC::PrepareAccess(int page) {
    pendingGhostHit = GhostHit::None;
    dropEvictedPage = false;

    if (Contains(t1, page) || Contains(t2, page)) {
        return;
    }

    auto b1Page = std::find(b1.begin(), b1.end(), page);
    if (b1Page != b1.end()) {
        const double ratio = std::max(
            static_cast<double>(b2.size()) / static_cast<double>(b1.size()),
            1.0);
        p = std::min(static_cast<double>(capacity), p + ratio);
        pendingGhostHit = GhostHit::B1;
        return;
    }

    auto b2Page = std::find(b2.begin(), b2.end(), page);
    if (b2Page != b2.end()) {
        const double ratio = std::max(
            static_cast<double>(b1.size()) / static_cast<double>(b2.size()),
            1.0);
        p = std::max(0.0, p - ratio);
        pendingGhostHit = GhostHit::B2;
        return;
    }

    // This is a new page, so apply ARC's ghost-list limits before replacement.
    TrimGhostLists();
}

void ARC::RecordAccess(int page) {
    auto t1Page = std::find(t1.begin(), t1.end(), page);
    if (t1Page != t1.end()) {
        t1.erase(t1Page);
        t2.push_front(page);
        pendingGhostHit = GhostHit::None;
        return;
    }

    auto t2Page = std::find(t2.begin(), t2.end(), page);
    if (t2Page != t2.end()) {
        t2.erase(t2Page);
        t2.push_front(page);
        pendingGhostHit = GhostHit::None;
        return;
    }

    auto b1Page = std::find(b1.begin(), b1.end(), page);
    if (b1Page != b1.end()) {
        b1.erase(b1Page);
        t2.push_front(page);
        pendingGhostHit = GhostHit::None;
        return;
    }

    auto b2Page = std::find(b2.begin(), b2.end(), page);
    if (b2Page != b2.end()) {
        b2.erase(b2Page);
        t2.push_front(page);
        pendingGhostHit = GhostHit::None;
        return;
    }

    // A page not previously tracked enters T1.
    t1.push_front(page);
    pendingGhostHit = GhostHit::None;
}

int ARC::Evict() {
    if (t1.empty() && t2.empty()) {
        throw std::logic_error("No page to evict");
    }

    // ARC's new-page case drops the LRU T1 page instead of retaining it in B1.
    if (pendingGhostHit == GhostHit::None &&
        t1.size() == capacity &&
        b1.empty()) {
        dropEvictedPage = true;
        return t1.back();
    }

    const bool replaceFromT1 =
        !t1.empty() &&
        (static_cast<double>(t1.size()) > p ||
         (pendingGhostHit == GhostHit::B2 &&
          static_cast<double>(t1.size()) == p));

    if (replaceFromT1) {
        return t1.back();
    }

    if (!t2.empty()) {
        return t2.back();
    }

    return t1.back();
}

void ARC::Remove(int page) {
    auto t1Page = std::find(t1.begin(), t1.end(), page);
    if (t1Page != t1.end()) {
        t1.erase(t1Page);
        if (!dropEvictedPage) {
            b1.push_front(page);
        }
        dropEvictedPage = false;
        return;
    }

    auto t2Page = std::find(t2.begin(), t2.end(), page);
    if (t2Page != t2.end()) {
        t2.erase(t2Page);
        b2.push_front(page);
        return;
    }

    throw std::logic_error("Evicted page is not tracked by ARC");
}

std::size_t ARC::Size() const {
    return t1.size() + t2.size();
}