#include "SpendLog.h"

void SpendLog::add(const Purchase& p) {
    purchases_.push_back(p);
    totalCents_ += p.cents;
    if (p.id >= nextId_) nextId_ = p.id + 1;
}