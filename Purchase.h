#pragma once

#include <expected>
#include <string>
#include <vector>

struct Purchase {
    int id = 0;
    int date = 0;
    std::string store;
    std::string category;
    long long cents = 0;
};

std::expected<int, std::string> parseDate(const std::string& text);
std::expected<long long, std::string> parseAmount(const std::string& text);
std::expected<Purchase, std::string> parsePurchase(const std::string& line, int id);

std::string formatDate(int date);
std::string formatCents(long long cents);
std::string formatPurchase(const Purchase& p);

struct LoadResult {
    std::vector<Purchase> purchases;
    std::vector<std::string> errors;
    bool opened = false;
    bool empty = false;
};

LoadResult loadCsv(const std::string& path, int firstId = 1);