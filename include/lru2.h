#ifndef LRU2_H
#define LRU2_H

#include "policy.h"
#include <cstddef>
#include <unordered_map>

class LRU2 : public Policy {
    private:
        struct AccessHistory {
            std::size_t mostRecent = 0;
            std::size_t secondMostRecent = 0;
            std::size_t accessCount = 0;
        };
    
        std::unordered_map<int, AccessHistory> history;
        std::size_t accessTime = 0;

    public:
        void RecordAccess(int page) override;
        int Evict() override;
        void Remove(int page) override;
        std::size_t Size() const override;
};

#endif