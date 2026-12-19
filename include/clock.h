
#ifndef CLOCK_H
#define CLOCK_H

#include "policy.h"
#include <vector>
#include <unordered_map>

class Clock : public Policy {
private:
    struct Frame {
        int page = -1;
        bool reference = false;
        bool occupied = false;
    };

    std::vector<Frame> frames;
    std::unordered_map<int, int> positions;

    int hand = 0;
    int replacementFrame = -1;

public:
    explicit Clock(int capacity);

    void RecordAccess(int page) override;
    int Evict() override;
    void Remove(int page) override;
    std::size_t Size() const override;
};

#endif
