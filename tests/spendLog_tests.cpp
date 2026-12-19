#include "DateTree.h"
#include "Purchase.h"
#include "SpendLog.h"
#include "TopHeap.h"
#include "TotalsTable.h"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <vector>

namespace {

int passed = 0;
int failed = 0;

void check(bool ok, const std::string& what) {
    std::cout << (ok ? "  PASS  " : "  FAIL  ") << what << '\n';
    if (ok) ++passed;
    else ++failed;
}

void section(const std::string& name) {
    std::cout << '\n' << name << '\n';
}

SpendLog& loadSample(SpendLog& log) {
    const LoadResult r = loadCsv("sample_data/purchases.csv", log.nextId());
    for (const Purchase& p : r.purchases) log.add(p);
    return log;
}

bool sameOrder(const std::vector<Purchase>& a, const std::vector<Purchase>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].id != b[i].id) return false;
    }
    return true;
}

void testMainWorkflow() {
    section("1. Main workflow: load the sample, ask for a date range and the top 5");
    SpendLog log;
    const LoadResult r = loadCsv("sample_data/purchases.csv", 1);
    check(r.opened && r.errors.empty(), "sample file opens with no bad lines");
    for (const Purchase& p : r.purchases) log.add(p);
    check(log.all().size() == 42, "42 purchases loaded");
    check(log.totalCents() == 161491, "overall total is $1614.91");

    const RangeResult dec = log.byDate().range(20261201, 20261215);
    check(dec.purchases.size() == 20, "range 2026-12-01..2026-12-15 has 20 purchases");
    check(dec.totalCents == 57405, "range total is $574.05 (hand-checked against the CSV)");
    bool ascending = true;
    for (std::size_t i = 1; i < dec.purchases.size(); ++i) {
        if (dec.purchases[i - 1].date > dec.purchases[i].date) ascending = false;
    }
    check(ascending, "range results come back in date order");
    check(dec.nodesVisited < log.byDate().size(), "range query skips part of the tree");

    const std::vector<Purchase> top = topPurchases(log.all(), 5);
    long long topTotal = 0;
    for (const Purchase& p : top) topTotal += p.cents;
    check(top.size() == 5 && top[0].store == "Best Buy" && top[0].cents == 24999,
          "biggest purchase is Best Buy $249.99");
    check(topTotal == 67391, "top 5 total is $673.91");
}

void testNormalTotals() {
    section("2. Normal case: category and store totals from the hash tables");
    SpendLog log;
    loadSample(log);
    const auto shopping = log.byCategory().find("Shopping");
    const auto groceries = log.byCategory().find("Groceries");
    const auto food = log.byCategory().find("Food");
    const auto shoprite = log.byStore().find("ShopRite");
    check(shopping && shopping->cents == 55119 && shopping->count == 6, "Shopping: $551.19 over 6");
    check(groceries && groceries->cents == 49332 && groceries->count == 7, "Groceries: $493.32 over 7");
    check(food && food->cents == 12757 && food->count == 13, "Food: $127.57 over 13");
    check(shoprite && shoprite->cents == 49332, "ShopRite store total: $493.32");
    check(log.byCategory().size() == 8 && log.byStore().size() == 14, "8 categories and 14 stores");
    check(!log.byCategory().find("food").has_value(), "lookups are case-sensitive (\"food\" not found)");

    long long categorySum = 0;
    for (const TotalEntry& e : log.byCategory().entries()) categorySum += e.cents;
    check(categorySum == log.totalCents(), "category totals add up to the overall total");
}

void testBoundaries() {
    section("3. Boundary cases");
    SpendLog empty;
    check(empty.byDate().range(20260101, 20261231).purchases.empty(), "range on an empty log returns nothing");
    check(topPurchases(empty.all(), 5).empty(), "top on an empty log returns nothing");
    check(empty.byDate().height() == 0, "empty tree has height 0");

    SpendLog log;
    loadSample(log);
    const RangeResult oneDay = log.byDate().range(20261226, 20261226);
    check(oneDay.purchases.size() == 1 && oneDay.totalCents == 3847, "one-day range on the last date: 1 purchase, $38.47");
    check(log.byDate().range(20261225, 20261225).purchases.empty(), "a day with no purchases returns 0");
    check(log.byDate().range(20261120, 20261226).purchases.size() == 42, "range covering every date returns all 42");
    check(topPurchases(log.all(), 100).size() == 42, "top 100 with only 42 purchases returns all 42");

    check(parseDate("2024-02-29").has_value(), "2024-02-29 is valid (leap year)");
    check(!parseDate("2026-02-29").has_value(), "2026-02-29 is rejected (not a leap year)");
    check(parseAmount("0").value_or(-1) == 0, "amount 0 is allowed");
    check(parseAmount("$5.5").value_or(-1) == 550, "\"$5.5\" parses as 550 cents");

    const LoadResult r = loadCsv("sample_data/empty.csv", 1);
    check(r.opened && r.empty && r.purchases.empty(), "empty file is reported as empty, not as a crash");
}

void testInvalidInput() {
    section("4. Invalid input and failure cases");
    const LoadResult r = loadCsv("sample_data/bad_rows.csv", 1);
    check(r.purchases.size() == 2, "only the 2 valid rows of bad_rows.csv are kept");
    check(r.errors.size() == 7, "7 bad rows are reported");
    const std::vector<std::string> expectedStarts = {"line 3:", "line 4:", "line 5:", "line 6:",
                                                     "line 7:", "line 8:", "line 9:"};
    bool linesRight = r.errors.size() == expectedStarts.size();
    for (std::size_t i = 0; linesRight && i < r.errors.size(); ++i) {
        if (r.errors[i].rfind(expectedStarts[i], 0) != 0) linesRight = false;
    }
    check(linesRight, "each error names the right line number");

    const LoadResult missing = loadCsv("sample_data/does_not_exist.csv", 1);
    check(!missing.opened && missing.errors.size() == 1, "missing file gives one clear error");

    check(!parsePurchase("2026-12-01,Wawa,Food", 1).has_value(), "3 fields rejected");
    check(!parsePurchase("2026-12-01,Wawa,Food,5,extra", 1).has_value(), "5 fields rejected");
    check(!parsePurchase("12/01/2026,Wawa,Food,5", 1).has_value(), "wrong date format rejected");
    check(!parsePurchase("2026-12-01,Wawa,Food,-5", 1).has_value(), "negative amount rejected");
    check(!parsePurchase("2026-12-01,Wawa,Food,1e5", 1).has_value(), "non-numeric amount rejected");
    check(!parsePurchase("2026-12-01,Wawa,,5", 1).has_value(), "blank category rejected");
}

void testRegression() {
    section("5. Regression and changed-input checks");

    DateTree sorted;
    for (int i = 0; i < 10000; ++i) {
        sorted.insert(Purchase{i + 1, 20260101 + (i % 28), "s", "c", 1});
    }
    check(sorted.height() <= 18,
          "10,000 date-ordered inserts keep the tree height at " + std::to_string(sorted.height())
              + " (a plain BST would be 10,000)");

    std::mt19937 rng(277);
    const std::vector<std::string> stores = {"ShopRite", "Wawa", "Target", "Amazon", "Shell", "CVS", "AMC"};
    const std::vector<std::string> cats = {"Groceries", "Food", "Shopping", "Gas", "Health", "Fun"};
    SpendLog log;
    std::map<std::string, long long> refCategory;
    std::map<std::string, long long> refStore;
    for (int i = 0; i < 1000; ++i) {
        const Purchase p{i + 1, 20260101 + static_cast<int>(rng() % 28) + 100 * static_cast<int>(rng() % 12),
                         stores[rng() % stores.size()], cats[rng() % cats.size()],
                         static_cast<long long>(rng() % 20000)};
        log.add(p);
        refCategory[p.category] += p.cents;
        refStore[p.store] += p.cents;
    }
    bool totalsMatch = log.byCategory().size() == refCategory.size() && log.byStore().size() == refStore.size();
    for (const auto& [key, cents] : refCategory) {
        const auto e = log.byCategory().find(key);
        if (!e || e->cents != cents) totalsMatch = false;
    }
    for (const auto& [key, cents] : refStore) {
        const auto e = log.byStore().find(key);
        if (!e || e->cents != cents) totalsMatch = false;
    }
    check(totalsMatch, "after 1,000 random adds, every hash-table total equals a full recomputation");

    std::vector<Purchase> byAmount = log.all();
    std::sort(byAmount.begin(), byAmount.end(), biggerPurchase);
    byAmount.resize(25);
    const std::vector<Purchase> before = log.all();
    check(sameOrder(topPurchases(log.all(), 25), byAmount), "heap top 25 equals sorting all 1,000 (reference)");
    check(sameOrder(log.all(), before), "taking the top N leaves the log unchanged");

    bool rangesMatch = true;
    for (int q = 0; q < 200; ++q) {
        int from = 20260101 + static_cast<int>(rng() % 1200);
        int to = 20260101 + static_cast<int>(rng() % 1200);
        if (from > to) std::swap(from, to);
        std::vector<Purchase> expected;
        for (const Purchase& p : log.all()) {
            if (p.date >= from && p.date <= to) expected.push_back(p);
        }
        std::sort(expected.begin(), expected.end(), [](const Purchase& a, const Purchase& b) {
            return a.date != b.date ? a.date < b.date : a.id < b.id;
        });
        if (!sameOrder(log.byDate().range(from, to).purchases, expected)) rangesMatch = false;
    }
    check(rangesMatch, "200 random range queries match a brute-force scan");

    SpendLog ties;
    ties.add(Purchase{1, 20261205, "B", "x", 1000});
    ties.add(Purchase{2, 20261201, "A", "x", 1000});
    ties.add(Purchase{3, 20261201, "C", "x", 1000});
    const std::vector<Purchase> tied = topPurchases(ties.all(), 3);
    check(tied.size() == 3 && tied[0].id == 2 && tied[1].id == 3 && tied[2].id == 1,
          "equal amounts: earlier date first, then smaller ID");
}

}

int main() {
    std::cout << "SpendLog tests (run from the repository root)\n";
    testMainWorkflow();
    testNormalTotals();
    testBoundaries();
    testInvalidInput();
    testRegression();
    std::cout << '\n' << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}