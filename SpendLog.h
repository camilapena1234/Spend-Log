#pragma once

#include "Purchase.h"

#include <vector>

class SpendLog {
public:
    void add(const Purchase& p);
    int nextId() const { return nextId_; }
    const std::vector<Purchase>& all() const { return purchases_; }
    long long totalCents() const { return totalCents_; }

private:
    std::vector<Purchase> purchases_;
    long long totalCents_ = 0;
    int nextId_ = 1;
};