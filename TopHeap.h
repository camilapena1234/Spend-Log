#pragma once

#include "Purchase.h"

#include <cstddef>
#include <optional>
#include <vector>

bool biggerPurchase(const Purchase& a, const Purchase& b);

class TopHeap {
public:
    explicit TopHeap(std::vector<Purchase> purchases);

    std::optional<Purchase> takeBiggest();
    std::size_t size() const { return heap_.size(); }
    std::size_t comparisons() const { return comparisons_; }

private:
    bool higher(const Purchase& a, const Purchase& b);
    void siftDown(std::size_t root);

    std::vector<Purchase> heap_;
    std::size_t comparisons_ = 0;
};

std::vector<Purchase> topPurchases(const std::vector<Purchase>& all, std::size_t n);