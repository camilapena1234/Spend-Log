#include "DateTree.h"

DateTree::~DateTree() {
    destroy(root_);
}

void DateTree::destroy(Node* node) {
    if (node == nullptr) return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

int DateTree::heightOf(const Node* node) {
    return node == nullptr ? 0 : node->height;
}

int DateTree::height() const {
    return heightOf(root_);
}

void DateTree::updateHeight(Node* node) {
    const int l = heightOf(node->left);
    const int r = heightOf(node->right);
    node->height = 1 + (l > r ? l : r);
}

DateTree::Node* DateTree::rotateLeft(Node* node) {
    Node* newRoot = node->right;
    node->right = newRoot->left;
    newRoot->left = node;
    updateHeight(node);
    updateHeight(newRoot);
    return newRoot;
}

DateTree::Node* DateTree::rotateRight(Node* node) {
    Node* newRoot = node->left;
    node->left = newRoot->right;
    newRoot->right = node;
    updateHeight(node);
    updateHeight(newRoot);
    return newRoot;
}

DateTree::Node* DateTree::rebalance(Node* node) {
    updateHeight(node);
    const int balance = heightOf(node->left) - heightOf(node->right);
    if (balance > 1) {
        if (heightOf(node->left->left) < heightOf(node->left->right)) {
            node->left = rotateLeft(node->left);
        }
        return rotateRight(node);
    }
    if (balance < -1) {
        if (heightOf(node->right->right) < heightOf(node->right->left)) {
            node->right = rotateRight(node->right);
        }
        return rotateLeft(node);
    }
    return node;
}

bool DateTree::comesBefore(const Purchase& a, const Purchase& b) {
    if (a.date != b.date) return a.date < b.date;
    return a.id < b.id;
}

DateTree::Node* DateTree::insertAt(Node* node, const Purchase& p) {
    if (node == nullptr) return new Node{p};
    if (comesBefore(p, node->purchase)) {
        node->left = insertAt(node->left, p);
    } else {
        node->right = insertAt(node->right, p);
    }
    return rebalance(node);
}

void DateTree::insert(const Purchase& p) {
    root_ = insertAt(root_, p);
    ++size_;
}

void DateTree::collect(const Node* node, int fromDate, int toDate, RangeResult& out) {
    if (node == nullptr) return;
    ++out.nodesVisited;
    const int date = node->purchase.date;
    if (date >= fromDate) collect(node->left, fromDate, toDate, out);
    if (date >= fromDate && date <= toDate) {
        out.purchases.push_back(node->purchase);
        out.totalCents += node->purchase.cents;
    }
    if (date <= toDate) collect(node->right, fromDate, toDate, out);
}

RangeResult DateTree::range(int fromDate, int toDate) const {
    RangeResult result;
    collect(root_, fromDate, toDate, result);
    return result;
}