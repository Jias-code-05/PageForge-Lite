#ifndef ARC_H
#define ARC_H

#include "policy.h"

#include <cstddef>
#include <list>

class ARC : public Policy {
public:
    explicit ARC(int capacity);

    void PrepareAccess(int page) override;
    void RecordAccess(int page) override;
    int Evict() override;
    void Remove(int page) override;
    std::size_t Size() const override;

private:
    enum class GhostHit {
        None,
        B1,
        B2
    };

    std::size_t capacity;
    double p = 0.0;

    std::list<int> t1;
    std::list<int> t2;
    std::list<int> b1;
    std::list<int> b2;

    GhostHit pendingGhostHit = GhostHit::None;
    bool dropEvictedPage = false;

    bool Contains(const std::list<int>& pages, int page) const;
    void TrimGhostLists();
};

#endif