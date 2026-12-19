# SpendLog — Initial Plan

*Written before any implementation code. Changes in direction are recorded at the bottom.*

## Pathway

**B. Original project**

## Problem and intended user

I don't have a clear picture of where my money goes each month. Bank apps show a long list of charges, but they don't easily answer questions like "how much did I spend on food in the first half of December?" or "what were my five biggest purchases?"

**User:** a student or anyone on a budget who logs purchases (by hand or by exporting a CSV) and wants quick answers from the command line, with no account or subscription.

## Core features

1. **Load and add purchases.** Read a CSV of `date,store,category,amount` and add purchases interactively.
2. **Totals by category and store.** Running totals that update instantly when a purchase is added.
3. **Date-range report.** List and total every purchase between two dates, in date order.
4. **Top-N biggest purchases.** Show the N largest purchases without sorting the whole log.

## Course concepts and the components I will implement

| Component | Course concept (assignment it builds on) | Used for |
|---|---|---|
| Separate-chaining hash table, `string → running total` | Hashing, Dictionary ADT (Assignment 6) | Category and store totals: O(1) average update and lookup |
| Binary search tree keyed by (date, purchase ID) | Binary trees and BSTs (Assignment 4, BST lesson) | Date-range queries, using an in-order traversal that skips subtrees outside the range |
| Array-based max-heap with sift-down | Heaps and priority queues (Assignment 8) | Top-N purchases: one O(n) build, then N removals of O(log n) each |

All three are written by hand. I won't use `std::unordered_map`, `std::map`, `std::sort` or `std::priority_queue` for these components. The STL is used only for `std::vector`, `std::string` and file I/O.

**Main algorithm I will analyze:** the date-range query in the BST.

## Success criteria

1. Loading the included `sample_data/purchases.csv` (40+ rows) and running `range 2026-12-01 2026-12-15` prints exactly the purchases in that range, in date order, and their total matches a total computed by hand in the tests.
2. After loading and after every `add`, the category and store totals equal a full recomputation from the raw list. A test checks this after 1,000 random adds.
3. `top 5` returns the same five purchases as sorting the full list, and the log itself is unchanged afterward.
4. Bad input (a malformed date, a negative or non-numeric amount, a missing column or an empty file) prints a clear error and never crashes.
5. The program builds with `g++ -std=c++23 -Wall -Wextra -pedantic` with no warnings, and all tests pass from a single command.

## Milestones

1. **Minimal working version:** the `Purchase` record, CSV loading with validation, and `list` and `add` commands.
2. **Hash table:** category and store totals.
3. **BST:** date-range queries.
4. **Max-heap:** top-N.
5. **Tests:** at least five categories (main workflow, normal, boundary, invalid input, regression), plus the random check against recomputation.
6. **README, analysis, demo walkthrough and AI reflection.**

I'll commit after each milestone.

## Changes in direction
- 2026-12-19: Added a `spent NAME` command for looking up one category or store,
  and a small hand-written insertion sort that prints totals largest-first. The
  number of categories and stores is small, so an O(k²) sort on k entries is fine.
  The data structures in the plan haven't changed.
- 2026-12-19: The sample CSV is already in date order, which would make a plain BST
  degenerate into a linked list (height n, O(n) per range query). I changed the date
  tree to a self-balancing AVL tree (rotations after each insert) so the height stays
  O(log n). Added a `stats` command that prints the tree height to show this.