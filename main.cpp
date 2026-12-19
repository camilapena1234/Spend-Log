#include "Purchase.h"
#include "SpendLog.h"
#include "TopHeap.h"
#include "TotalsTable.h"

#include <cstddef>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace {

void printHelp() {
    std::cout << "Commands:\n"
              << "  list                                   show every purchase\n"
              << "  add YYYY-MM-DD,store,category,amount   add a purchase\n"
              << "  totals category | totals store         spending totals, largest first\n"
              << "  spent NAME                             total for one category or store\n"
              << "  range FROM TO                          purchases between two dates (YYYY-MM-DD)\n"
              << "  top [N]                                N biggest purchases (default 5)\n"
              << "  stats                                  data-structure sizes\n"
              << "  load FILE.csv                          add purchases from a CSV file\n"
              << "  help                                   show this list\n"
              << "  quit                                   exit\n";
}

void loadInto(SpendLog& log, const std::string& path) {
    const LoadResult result = loadCsv(path, log.nextId());
    for (const Purchase& p : result.purchases) log.add(p);
    for (const std::string& e : result.errors) std::cout << "error: " << e << '\n';
    if (result.empty) {
        std::cout << "error: file has no purchases: " << path << '\n';
    } else if (result.opened) {
        std::cout << "Loaded " << result.purchases.size() << " purchase(s) from " << path;
        if (!result.errors.empty()) std::cout << ", skipped " << result.errors.size() << " bad line(s)";
        std::cout << ".\n";
    }
}

void listAll(const SpendLog& log) {
    if (log.all().empty()) {
        std::cout << "No purchases yet.\n";
        return;
    }
    for (const Purchase& p : log.all()) std::cout << formatPurchase(p) << '\n';
    std::cout << log.all().size() << " purchase(s), total " << formatCents(log.totalCents()) << '\n';
}

void sortByTotalDescending(std::vector<TotalEntry>& rows) {
    for (std::size_t i = 1; i < rows.size(); ++i) {
        TotalEntry moving = rows[i];
        std::size_t j = i;
        while (j > 0 && (rows[j - 1].cents < moving.cents
                         || (rows[j - 1].cents == moving.cents && rows[j - 1].key > moving.key))) {
            rows[j] = rows[j - 1];
            --j;
        }
        rows[j] = moving;
    }
}

void printTotals(const SpendLog& log, const TotalsTable& table, const std::string& label) {
    std::vector<TotalEntry> rows = table.entries();
    if (rows.empty()) {
        std::cout << "No purchases yet.\n";
        return;
    }
    sortByTotalDescending(rows);
    std::cout << std::left << std::setw(20) << label << std::right << std::setw(12) << "Total"
              << std::setw(8) << "Count" << std::setw(8) << "Share" << '\n';
    for (const TotalEntry& row : rows) {
        const long long share = log.totalCents() == 0 ? 0 : (row.cents * 1000 + log.totalCents() / 2) / log.totalCents();
        std::cout << std::left << std::setw(20) << row.key << std::right << std::setw(12) << formatCents(row.cents)
                  << std::setw(8) << row.count << std::setw(6) << share / 10 << '.' << share % 10 << "%\n";
    }
    std::cout << std::left << std::setw(20) << "All" << std::right << std::setw(12) << formatCents(log.totalCents())
              << std::setw(8) << log.all().size() << '\n';
}

void printSpent(const SpendLog& log, const std::string& name) {
    bool found = false;
    if (const auto c = log.byCategory().find(name)) {
        std::cout << "Category " << name << ": " << formatCents(c->cents) << " over " << c->count << " purchase(s)\n";
        found = true;
    }
    if (const auto s = log.byStore().find(name)) {
        std::cout << "Store " << name << ": " << formatCents(s->cents) << " over " << s->count << " purchase(s)\n";
        found = true;
    }
    if (!found) std::cout << "No category or store named \"" << name << "\" (names are case-sensitive)\n";
}

void printRange(const SpendLog& log, const std::string& args) {
    std::istringstream in(args);
    std::string fromText;
    std::string toText;
    std::string extra;
    if (!(in >> fromText >> toText) || (in >> extra)) {
        std::cout << "error: usage: range YYYY-MM-DD YYYY-MM-DD\n";
        return;
    }
    const auto from = parseDate(fromText);
    if (!from) {
        std::cout << "error: " << from.error() << '\n';
        return;
    }
    const auto to = parseDate(toText);
    if (!to) {
        std::cout << "error: " << to.error() << '\n';
        return;
    }
    if (*from > *to) {
        std::cout << "error: start date " << fromText << " is after end date " << toText << '\n';
        return;
    }
    const RangeResult result = log.byDate().range(*from, *to);
    for (const Purchase& p : result.purchases) std::cout << formatPurchase(p) << '\n';
    std::cout << result.purchases.size() << " purchase(s) from " << fromText << " to " << toText
              << ", total " << formatCents(result.totalCents) << "  (visited " << result.nodesVisited
              << " of " << log.byDate().size() << " tree nodes)\n";
}

void printTop(const SpendLog& log, const std::string& args) {
    std::size_t n = 5;
    if (!args.empty()) {
        bool digits = args.size() <= 6;
        for (char c : args) {
            if (c < '0' || c > '9') digits = false;
        }
        if (!digits || std::stoul(args) == 0) {
            std::cout << "error: usage: top N   (N is a whole number from 1 to 999999)\n";
            return;
        }
        n = std::stoul(args);
    }
    if (log.all().empty()) {
        std::cout << "No purchases yet.\n";
        return;
    }
    TopHeap heap(log.all());
    const std::size_t buildComparisons = heap.comparisons();
    std::size_t shown = 0;
    long long total = 0;
    while (shown < n) {
        const auto next = heap.takeBiggest();
        if (!next) break;
        ++shown;
        total += next->cents;
        std::cout << std::setw(3) << shown << ". " << formatPurchase(*next) << '\n';
    }
    std::cout << "Top " << shown << " of " << log.all().size() << " purchase(s) total " << formatCents(total)
              << "  (" << buildComparisons << " comparisons to build the heap, "
              << heap.comparisons() - buildComparisons << " to take " << shown << ")\n";
}

void printStats(const SpendLog& log) {
    std::cout << "Purchases:        " << log.all().size() << '\n'
              << "Date tree:        " << log.byDate().size() << " nodes, height " << log.byDate().height() << '\n'
              << "Category table:   " << log.byCategory().size() << " keys in " << log.byCategory().bucketCount()
              << " buckets, longest chain " << log.byCategory().longestChain() << '\n'
              << "Store table:      " << log.byStore().size() << " keys in " << log.byStore().bucketCount()
              << " buckets, longest chain " << log.byStore().longestChain() << '\n';
}

}

int main(int argc, char* argv[]) {
    SpendLog log;
    std::cout << "SpendLog - type 'help' for commands.\n";
    for (int i = 1; i < argc; ++i) loadInto(log, argv[i]);

    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
        std::istringstream in(line);
        std::string command;
        in >> command;
        std::string rest;
        std::getline(in, rest);
        if (!rest.empty() && rest[0] == ' ') rest.erase(0, 1);

        if (command.empty()) {
            continue;
        } else if (command == "quit" || command == "exit") {
            break;
        } else if (command == "help") {
            printHelp();
        } else if (command == "list") {
            listAll(log);
        } else if (command == "totals") {
            if (rest == "category") printTotals(log, log.byCategory(), "Category");
            else if (rest == "store") printTotals(log, log.byStore(), "Store");
            else std::cout << "error: usage: totals category | totals store\n";
        } else if (command == "spent") {
            if (rest.empty()) std::cout << "error: usage: spent NAME\n";
            else printSpent(log, rest);
        } else if (command == "range") {
            printRange(log, rest);
        } else if (command == "top") {
            printTop(log, rest);
        } else if (command == "stats") {
            printStats(log);
        } else if (command == "load") {
            if (rest.empty()) std::cout << "error: usage: load FILE.csv\n";
            else loadInto(log, rest);
        } else if (command == "add") {
            const auto parsed = parsePurchase(rest, log.nextId());
            if (parsed) {
                log.add(*parsed);
                std::cout << "Added " << formatPurchase(*parsed) << '\n';
            } else {
                std::cout << "error: " << parsed.error() << '\n';
            }
        } else {
            std::cout << "error: unknown command \"" << command << "\" (type 'help')\n";
        }
    }
    std::cout << '\n';
    return 0;
}