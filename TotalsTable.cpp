#include "TotalsTable.h"

TotalsTable::TotalsTable(std::size_t initialBuckets)
    : buckets_(initialBuckets == 0 ? 1 : initialBuckets, nullptr) {}

TotalsTable::~TotalsTable() {
    for (Node* head : buckets_) {
        while (head != nullptr) {
            Node* doomed = head;
            head = head->next;
            delete doomed;
        }
    }
}

std::size_t TotalsTable::hash(const std::string& key) {
    std::size_t h = 14695981039346656037ull;
    for (unsigned char c : key) {
        h ^= c;
        h *= 1099511628211ull;
    }
    return h;
}

std::size_t TotalsTable::indexFor(const std::string& key) const {
    return hash(key) % buckets_.size();
}

void TotalsTable::add(const std::string& key, long long cents) {
    const std::size_t index = indexFor(key);
    for (Node* node = buckets_[index]; node != nullptr; node = node->next) {
        if (node->entry.key == key) {
            node->entry.cents += cents;
            node->entry.count += 1;
            return;
        }
    }
    buckets_[index] = new Node{TotalEntry{key, cents, 1}, buckets_[index]};
    ++size_;
    if (size_ * 4 > buckets_.size() * 3) {
        rehash(buckets_.size() * 2);
    }
}

std::optional<TotalEntry> TotalsTable::find(const std::string& key) const {
    for (Node* node = buckets_[indexFor(key)]; node != nullptr; node = node->next) {
        if (node->entry.key == key) return node->entry;
    }
    return std::nullopt;
}

std::vector<TotalEntry> TotalsTable::entries() const {
    std::vector<TotalEntry> all;
    all.reserve(size_);
    for (Node* node : buckets_) {
        for (; node != nullptr; node = node->next) all.push_back(node->entry);
    }
    return all;
}

std::size_t TotalsTable::longestChain() const {
    std::size_t longest = 0;
    for (Node* node : buckets_) {
        std::size_t length = 0;
        for (; node != nullptr; node = node->next) ++length;
        if (length > longest) longest = length;
    }
    return longest;
}

void TotalsTable::rehash(std::size_t newBucketCount) {
    std::vector<Node*> fresh(newBucketCount, nullptr);
    for (Node* head : buckets_) {
        while (head != nullptr) {
            Node* moving = head;
            head = head->next;
            const std::size_t index = hash(moving->entry.key) % newBucketCount;
            moving->next = fresh[index];
            fresh[index] = moving;
        }
    }
    buckets_.swap(fresh);
}