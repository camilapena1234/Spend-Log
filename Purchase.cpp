#include "Purchase.h"

#include <cctype>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace {

std::string trim(const std::string& s) {
    std::size_t first = 0;
    std::size_t last = s.size();
    while (first < last && std::isspace(static_cast<unsigned char>(s[first]))) ++first;
    while (last > first && std::isspace(static_cast<unsigned char>(s[last - 1]))) --last;
    return s.substr(first, last - first);
}

bool allDigits(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

int daysInMonth(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2) {
        const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
        return leap ? 29 : 28;
    }
    return days[month - 1];
}

std::vector<std::string> splitCommas(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    std::istringstream in(line);
    while (std::getline(in, field, ',')) {
        fields.push_back(trim(field));
    }
    if (!line.empty() && line.back() == ',') fields.push_back("");
    return fields;
}

}

std::expected<int, std::string> parseDate(const std::string& raw) {
    const std::string text = trim(raw);
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        return std::unexpected("date must look like YYYY-MM-DD: \"" + text + "\"");
    }
    const std::string y = text.substr(0, 4);
    const std::string m = text.substr(5, 2);
    const std::string d = text.substr(8, 2);
    if (!allDigits(y) || !allDigits(m) || !allDigits(d)) {
        return std::unexpected("date must look like YYYY-MM-DD: \"" + text + "\"");
    }
    const int year = std::stoi(y);
    const int month = std::stoi(m);
    const int day = std::stoi(d);
    if (month < 1 || month > 12) {
        return std::unexpected("month out of range in \"" + text + "\"");
    }
    if (day < 1 || day > daysInMonth(year, month)) {
        return std::unexpected("day out of range in \"" + text + "\"");
    }
    return year * 10000 + month * 100 + day;
}

std::expected<long long, std::string> parseAmount(const std::string& raw) {
    std::string text = trim(raw);
    if (!text.empty() && text[0] == '$') text = text.substr(1);
    if (text.empty()) {
        return std::unexpected("amount is missing");
    }
    if (text[0] == '-') {
        return std::unexpected("amount cannot be negative: \"" + text + "\"");
    }
    const std::size_t dot = text.find('.');
    const std::string whole = text.substr(0, dot);
    std::string frac = dot == std::string::npos ? "" : text.substr(dot + 1);
    if (!allDigits(whole) || (dot != std::string::npos && !allDigits(frac)) || frac.size() > 2) {
        return std::unexpected("amount must be a number like 12.34: \"" + text + "\"");
    }
    if (whole.size() > 9) {
        return std::unexpected("amount is too large: \"" + text + "\"");
    }
    while (frac.size() < 2) frac += '0';
    return std::stoll(whole) * 100 + std::stoll(frac);
}

std::expected<Purchase, std::string> parsePurchase(const std::string& line, int id) {
    const std::vector<std::string> fields = splitCommas(line);
    if (fields.size() != 4) {
        return std::unexpected("expected 4 fields (date,store,category,amount), found "
                               + std::to_string(fields.size()));
    }
    const auto date = parseDate(fields[0]);
    if (!date) return std::unexpected(date.error());
    if (fields[1].empty()) return std::unexpected("store is missing");
    if (fields[2].empty()) return std::unexpected("category is missing");
    const auto cents = parseAmount(fields[3]);
    if (!cents) return std::unexpected(cents.error());
    return Purchase{id, *date, fields[1], fields[2], *cents};
}

std::string formatDate(int date) {
    std::ostringstream out;
    out << std::setfill('0') << std::setw(4) << date / 10000 << '-'
        << std::setw(2) << (date / 100) % 100 << '-'
        << std::setw(2) << date % 100;
    return out.str();
}

std::string formatCents(long long cents) {
    std::ostringstream out;
    out << '$' << cents / 100 << '.' << std::setfill('0') << std::setw(2) << cents % 100;
    return out.str();
}

std::string formatPurchase(const Purchase& p) {
    std::ostringstream out;
    out << '#' << std::left << std::setw(4) << p.id << ' ' << formatDate(p.date) << "  "
        << std::setw(18) << p.store << ' ' << std::setw(14) << p.category << ' '
        << std::right << std::setw(10) << formatCents(p.cents);
    return out.str();
}

LoadResult loadCsv(const std::string& path, int firstId) {
    LoadResult result;
    std::ifstream in(path);
    if (!in) {
        result.errors.push_back("could not open file: " + path);
        return result;
    }
    result.opened = true;
    std::string line;
    int lineNumber = 0;
    int nextId = firstId;
    while (std::getline(in, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;
        if (lineNumber == 1 && trim(line).rfind("date", 0) == 0) continue;
        auto parsed = parsePurchase(line, nextId);
        if (parsed) {
            result.purchases.push_back(*parsed);
            ++nextId;
        } else {
            result.errors.push_back("line " + std::to_string(lineNumber) + ": " + parsed.error());
        }
    }
    if (result.purchases.empty() && result.errors.empty()) {
        result.empty = true;
    }
    return result;
}