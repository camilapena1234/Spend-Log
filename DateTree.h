#pragma once

#include "Purchase.h"

#include <cstddef>
#include <vector>

struct RangeResult {
    std::vector<Purchase> purchases;
    long long totalCents = 0;
    std::size_t nodesVisited = 0;
};

class DateTree {
public:
    DateTree() = default;
    ~DateTree();

    DateTree(const DateTree&) = delete;
    DateTree& operator=(const DateTree&) = delete;

    void insert(const Purchase& p);
    RangeResult range(int fromDate, int toDate) const;

    std::size_t size() const { return size_; }
    int height() const;

private:
    struct Node {
        Purchase purchase;
        Node* left = nullptr;
        Node* right = nullptr;
        int height = 1;
    };

    static int heightOf(const Node* node);
    static void updateHeight(Node* node);
    static Node* rotateLeft(Node* node);
    static Node* rotateRight(Node* node);
    static Node* rebalance(Node* node);
    static bool comesBefore(const Purchase& a, const Purchase& b);
    static Node* insertAt(Node* node, const Purchase& p);
    static void collect(const Node* node, int fromDate, int toDate, RangeResult& out);
    static void destroy(Node* node);

    Node* root_ = nullptr;
    std::size_t size_ = 0;
};