#pragma once

#include "DateTree.h"
#include "Purchase.h"
#include "TotalsTable.h"

#include <vector>

class SpendLog {
public:
    void add(const Purchase& p);
    int nextId() const { return nextId_; }
    const std::vector<Purchase>& all() const { return purchases_; }
    long long totalCents() const { return totalCents_; }
    const TotalsTable& byCategory() const { return byCategory_; }
    const TotalsTable& byStore() const { return byStore_; }
    const DateTree& byDate() const { return byDate_; }

private:
    std::vector<Purchase> purchases_;
    TotalsTable byCategory_;
    TotalsTable byStore_;
    DateTree byDate_;
    long long totalCents_ = 0;
    int nextId_ = 1;
};