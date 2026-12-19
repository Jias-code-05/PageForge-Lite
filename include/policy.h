#ifndef POLICY_H
#define POLICY_H

#include <cstddef>

class Policy {
public:
    virtual void PrepareAccess(int page) {
        (void)page;
    }

    virtual void RecordAccess(int page) = 0;
    virtual int Evict() = 0;
    virtual void Remove(int page) = 0;
    virtual std::size_t Size() const = 0;

    virtual ~Policy() = default;
};

#endif