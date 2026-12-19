#include "Purchase.h"
#include "SpendLog.h"

#include <iostream>
#include <sstream>
#include <string>

namespace {

void printHelp() {
    std::cout << "Commands:\n"
              << "  list                                   show every purchase\n"
              << "  add YYYY-MM-DD,store,category,amount   add a purchase\n"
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