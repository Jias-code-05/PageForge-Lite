
#ifndef LRU_H
#define LRU_H

#include "policy.h"
#include <list>
#include <unordered_map>

class LRU : public Policy {
private:
    std::list<int> pages;
    std::unordered_map<int, std::list<int>::iterator> positions;

public:
    void RecordAccess(int page) override;
    int Evict() override;
    void Remove(int page) override;
    std::size_t Size() const override;
};

#endif
