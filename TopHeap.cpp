#include "TopHeap.h"

#include <utility>

bool biggerPurchase(const Purchase& a, const Purchase& b) {
    if (a.cents != b.cents) return a.cents > b.cents;
    if (a.date != b.date) return a.date < b.date;
    return a.id < b.id;
}

TopHeap::TopHeap(std::vector<Purchase> purchases) : heap_(std::move(purchases)) {
    for (std::size_t parent = heap_.size() / 2; parent > 0; --parent) {
        siftDown(parent - 1);
    }
}

bool TopHeap::higher(const Purchase& a, const Purchase& b) {
    ++comparisons_;
    return biggerPurchase(a, b);
}

void TopHeap::siftDown(std::size_t root) {
    const std::size_t n = heap_.size();
    while (root < n / 2) {
        std::size_t child = 2 * root + 1;
        const std::size_t right = child + 1;
        if (right < n && higher(heap_[right], heap_[child])) child = right;
        if (!higher(heap_[child], heap_[root])) return;
        std::swap(heap_[root], heap_[child]);
        root = child;
    }
}

std::optional<Purchase> TopHeap::takeBiggest() {
    if (heap_.empty()) return std::nullopt;
    Purchase biggest = std::move(heap_.front());
    if (heap_.size() > 1) heap_.front() = std::move(heap_.back());
    heap_.pop_back();
    siftDown(0);
    return biggest;
}

std::vector<Purchase> topPurchases(const std::vector<Purchase>& all, std::size_t n) {
    TopHeap heap(all);
    std::vector<Purchase> top;
    while (top.size() < n) {
        auto next = heap.takeBiggest();
        if (!next) break;
        top.push_back(*next);
    }
    return top;
}