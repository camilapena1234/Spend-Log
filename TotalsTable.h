#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

struct TotalEntry {
    std::string key;
    long long cents = 0;
    int count = 0;
};

class TotalsTable {
public:
    explicit TotalsTable(std::size_t initialBuckets = 8);
    ~TotalsTable();

    TotalsTable(const TotalsTable&) = delete;
    TotalsTable& operator=(const TotalsTable&) = delete;

    void add(const std::string& key, long long cents);
    std::optional<TotalEntry> find(const std::string& key) const;
    std::vector<TotalEntry> entries() const;

    std::size_t size() const { return size_; }
    std::size_t bucketCount() const { return buckets_.size(); }
    std::size_t longestChain() const;

private:
    struct Node {
        TotalEntry entry;
        Node* next;
    };

    static std::size_t hash(const std::string& key);
    std::size_t indexFor(const std::string& key) const;
    void rehash(std::size_t newBucketCount);

    std::vector<Node*> buckets_;
    std::size_t size_ = 0;
};