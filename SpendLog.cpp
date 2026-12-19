#include "SpendLog.h"

void SpendLog::add(const Purchase& p) {
    purchases_.push_back(p);
    byCategory_.add(p.category, p.cents);
    byStore_.add(p.store, p.cents);
    byDate_.insert(p);
    totalCents_ += p.cents;
    if (p.id >= nextId_) nextId_ = p.id + 1;
}