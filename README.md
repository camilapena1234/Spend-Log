# SpendLog: a command-line spending tracker

CIS 277 Major Applied Project: GitHub Showcase · C++23

SpendLog loads a CSV of purchases and answers three questions quickly:
- How much have I spent in each category and at each store?
- What did I spend between two dates?
- What were my biggest purchases?

It needs no account or internet connection. Everything runs locally on sample data included in this repository.

---

## 1. Project Overview and Chosen Pathway

**Pathway: B. Original project.** Solo project.

**Problem.** A bank app shows a long list of charges, but it doesn't easily answer "how much did I spend on food in the first half of December?" or "what were my five biggest purchases?"

**Intended user.** A student, or anyone on a budget, who logs purchases or exports them to a CSV and wants quick answers from the command line.

**What works:**
- Loading a CSV, with line-by-line validation and clear error messages.
- Adding purchases interactively.
- Category and store totals.
- `spent` lookups for one category or store.
- Date-range reports.
- Top-N biggest purchases.
- A `stats` command that shows the internal data-structure sizes.

**What is incomplete or not included:**
- There's no delete or edit command.
- Added purchases aren't saved back to the CSV. Each run starts from the files you load.
- See [Limitations](#8-complexity-tradeoffs-and-limitations).

## 2. Initial Plan and Success Criteria

The full plan is in [`PLAN.md`](PLAN.md). It was committed first, before any code. Changes in direction are recorded at the bottom of that file.

| # | Success criterion (from the plan) | Status | Evidence |
|---|---|---|---|
| 1 | `range 2026-12-01 2026-12-15` on the sample prints exactly those purchases, in date order, with a total that matches a hand-checked value | ✅ Met: 20 purchases, $574.05 | Test section 1, `demo/transcript.txt` |
| 2 | Category and store totals equal a full recomputation after every add, including 1,000 random adds | ✅ Met | Test section 5 |
| 3 | `top 5` matches sorting the full list, and the log is unchanged afterward | ✅ Met: checked with top 25 of 1,000 | Test section 5 |
| 4 | Bad input gives a clear error and never crashes | ✅ Met | Test section 4, `demo/transcript.txt` |
| 5 | Builds with `-Wall -Wextra -pedantic` with no warnings, and all tests pass from one command | ✅ Met: 44/44 | [Tests and Results](#6-tests-and-results) |

**Milestones.** Each milestone is one commit in the history:

1. Plan
2. Purchase record, CSV loading, `list`/`add`
3. Hash table
4. AVL date tree
5. Max-heap top-N
6. Tests
7. README and demo

## 3. Data Structures, Algorithms, and Design Decisions

I wrote all three main components by hand. None of them use `std::unordered_map`, `std::map`, `std::sort` or `std::priority_queue`. The program uses the standard library only for `std::vector`, `std::string`, `std::expected`/`std::optional` and file I/O.

### 3.1 Separate-chaining hash table: `TotalsTable.h` / `TotalsTable.cpp`

*Course concept: hashing and the Dictionary ADT (Assignment 6), plus linked lists and dynamic memory (Assignment 3).*

- An array of buckets (`std::vector<Node*>`). Each bucket is a singly linked list of nodes created with `new` and freed in the destructor. Copying is disabled, so two tables can never free the same nodes.
- **Hash:** 64-bit FNV-1a over the key's bytes (`TotalsTable::hash`).
- **`add(key, cents)`** walks one chain. If the key is there, it updates the total and count. Otherwise it pushes a new node onto the front of the chain.
- **Resizing:** when the load factor goes over 0.75, `rehash` doubles the bucket count. It relinks the existing nodes into the new array, so no nodes are copied.
- **Used for:** `SpendLog` keeps two tables, `byCategory_` and `byStore_`. Every `SpendLog::add` updates both, so `totals` and `spent` never have to rescan the purchase list.

### 3.2 AVL-balanced binary search tree keyed by date: `DateTree.h` / `DateTree.cpp`

*Course concept: binary trees, BSTs and recursion (Assignment 4, the BST lesson, Week 7).*

- Nodes are ordered by `(date, purchase ID)`. The ID makes every key unique, so purchases on the same date stay in the order they were added.
- **`insertAt`** is a recursive BST insert. On the way back up, it calls `rebalance`, which does a single or double rotation (`rotateLeft`/`rotateRight`) whenever one side becomes more than 1 level taller.
- **`collect`** is the range query. It's a recursive in-order traversal that skips whole subtrees outside the range:
  - It goes left only if `node.date >= from`.
  - It goes right only if `node.date <= to`.
- **Used for:** the `range FROM TO` command. The output reports how many nodes were visited. For Dec 1–15 on the sample, it visited 24 of 42 nodes.

**Design decision: the problem I found.** The sample CSV is in date order, like most bank exports. Inserting sorted keys into a plain BST sends every node to the right, so the tree becomes a linked list of height *n*, and every range query costs O(*n*). I added AVL balancing to keep the height at O(log *n*). The regression test inserts 10,000 date-ordered purchases and checks that the height stays small. It's **14**; a plain BST would be 10,000. This change is recorded in `PLAN.md`.

### 3.3 Array-based max-heap: `TopHeap.h` / `TopHeap.cpp`

*Course concept: heaps and priority queues (Assignment 8).*

- **The constructor** copies the purchases and builds a max-heap bottom-up. It calls `siftDown` on each parent from the last one back to the root, which costs O(*n*).
- **`takeBiggest`** saves the root, moves the last element up to the root, shrinks the vector, and repairs the heap with an iterative `siftDown`.
- **Priority** (`biggerPurchase`): the larger amount comes first. If amounts are equal, the earlier date wins, then the smaller ID.
- **Used for:** the `top [N]` command. The heap works on a copy, so the log isn't changed. The output prints how many comparisons the build and the takes used.

### 3.4 Supporting code

- **`Purchase.cpp`** handles parsing and validation. It checks the date format, real calendar days (including leap years), and amounts stored as integer cents, so there's no floating-point rounding.
- **`main.cpp`** is the command loop. It also has a small hand-written insertion sort that orders the totals largest-first for display. The number of categories and stores *k* is small, so O(*k*²) is fine there.

## 4. My Contribution

This is a solo project. All files in the repository are part of my submission.

| Area | Files | Commit |
|---|---|---|
| Plan and design decisions | `PLAN.md` | "Initial plan", plus the change notes in later commits |
| CSV parsing and validation | `Purchase.h`, `Purchase.cpp`, `sample_data/purchases.csv` | Milestone 1 |
| Hash table | `TotalsTable.h`, `TotalsTable.cpp`, `SpendLog.*` | Milestone 2 |
| AVL date tree | `DateTree.h`, `DateTree.cpp` | Milestone 3 |
| Max-heap top-N | `TopHeap.h`, `TopHeap.cpp` | Milestone 4 |
| Tests and fixtures | `tests/spendlog_tests.cpp`, `sample_data/bad_rows.csv`, `sample_data/empty.csv` | Milestone 5 |
| Documentation and demo | `README.md`, `demo/` | Milestone 6 |

The code was written with AI assistance. See [AI Use and Reflection](#9-ai-use-and-reflection) for exactly what that covered and how I checked it.

## 5. Setup and Run Instructions

**Dependencies:**
- A C++23 compiler, such as GCC 13 or newer. I used MSYS2 UCRT64 g++ on Windows.
- No libraries, accounts or network access.

**Build and run** from the repository root:
```
g++ -std=c++23 -Wall -Wextra -pedantic main.cpp Purchase.cpp SpendLog.cpp TotalsTable.cpp DateTree.cpp TopHeap.cpp -o spendlog
./spendlog sample_data/purchases.csv
```
On Windows PowerShell, run `.\spendlog.exe sample_data\purchases.csv`.

**Commands:**

| Command | What it does |
|---|---|
| `list` | Shows every purchase |
| `add YYYY-MM-DD,store,category,amount` | Adds a purchase, e.g. `add 2026-12-27,ShopRite,Groceries,12.50` |
| `totals category` / `totals store` | Totals, count and share, largest first |
| `spent NAME` | Total for one category or store (case-sensitive) |
| `range FROM TO` | Purchases and total between two dates, inclusive |
| `top [N]` | The N biggest purchases (default 5) |
| `stats` | Tree height and hash-table sizes |
| `load FILE.csv` | Adds purchases from another CSV |
| `help`, `quit` | |

**Input format.** A CSV with the header `date,store,category,amount`. Amounts can have up to 2 decimal places and an optional `$`. Bad rows are skipped and reported by line number.

## 6. Tests and Results

**Run the tests** from the repository root, because the tests read the files in `sample_data/`:
```
g++ -std=c++23 -Wall -Wextra -pedantic -I. tests/spendlog_tests.cpp Purchase.cpp SpendLog.cpp TotalsTable.cpp DateTree.cpp TopHeap.cpp -o spendlog_tests
./spendlog_tests
```

**Result: `44 passed, 0 failed`**, built with no warnings.

The tests use `std::sort` and `std::map` only as independent reference answers to compare against. The program itself doesn't use them.

| # | Category | Input / setup | Expected | Actual | Result |
|---|---|---|---|---|---|
| 1 | Main workflow | Load `purchases.csv`, then `range 2026-12-01 2026-12-15` | 20 purchases, $574.05, in date order, fewer than 42 nodes visited | 20 purchases, $574.05, sorted, 24 of 42 nodes | PASS |
| 2 | Main workflow | Load sample, then `top 5` | Best Buy $249.99 first, total $673.91 | Same | PASS |
| 3 | Normal | Load sample, then category and store totals | Shopping $551.19 (6), Groceries $493.32 (7), Food $127.57 (13), ShopRite $493.32. Category totals add up to $1614.91 | Same | PASS |
| 4 | Boundary | Empty log: `range`, `top` | Nothing returned, no crash, height 0 | Same | PASS |
| 5 | Boundary | One-day range on the last date (12-26); a day with no purchases (12-25); a range covering everything | 1 purchase ($38.47); 0; all 42 | Same | PASS |
| 6 | Boundary | `top 100` with 42 purchases | Returns all 42 | 42 | PASS |
| 7 | Boundary | Dates `2024-02-29` and `2026-02-29`; amounts `0` and `$5.5`; `empty.csv` | Leap day accepted, non-leap day rejected; 0 and 550 cents; reported as empty | Same | PASS |
| 8 | Invalid input | `bad_rows.csv`: 2 good rows and 7 bad (month 13, Feb 30, negative, `abc`, 3 fields, blank store, 3 decimal places) | 2 loaded, 7 errors, each with the right line number | Same | PASS |
| 9 | Invalid input | A missing file; 5 fields; `12/01/2026`; `-5`; `1e5`; blank category | One clear error each, no crash | Same | PASS |
| 10 | Regression | 10,000 purchases inserted in date order | Tree height stays O(log n), not n | Height 14 | PASS |
| 11 | Regression | 1,000 random adds | Every category and store total equals a full recomputation | All match | PASS |
| 12 | Regression | Heap top 25 of 1,000 vs. a full sort; log before vs. after | Same 25 in the same order; log unchanged | Same | PASS |
| 13 | Regression | 200 random date ranges vs. a brute-force scan | Identical results and order | All match | PASS |
| 14 | Ties | Three purchases of $10.00 on 12-05 (ID 1), 12-01 (ID 2) and 12-01 (ID 3) | Order is 2, 3, 1 | 2, 3, 1 | PASS |

**A problem I investigated.** I suspected the date tree would perform badly on real data, because exported CSVs are sorted by date. A plain BST built from sorted keys has height *n*. I confirmed this was a real risk and added AVL balancing. The `stats` command and test 10 check it: the sample gives height 6 for 42 nodes, and 10,000 sorted inserts give height 14.

**A problem I ruled out.** I checked whether `spent food` (lowercase) should find `Food`. It doesn't, because keys are case-sensitive. I decided to keep it that way and document it, instead of changing how names are stored. Test 3 checks that this behavior is intentional.

## 7. Demonstration

- - **Walkthrough (annotated screenshots, in place of a video):**
  1. ![Date-range query](demo/01-range.png): `range 2026-12-01 2026-12-15` returns 20 purchases totaling $574.05 and visits only 24 of the 42 tree nodes, because the AVL range query skips subtrees outside the dates.
  2. ![Top 5 and stats](demo/02-top-stats.png): `top 5` uses the max-heap (74 comparisons to build, then 42 to take 5), and `stats` shows the date tree at height 6 for 42 nodes.
  3. ![Category totals](demo/03-totals.png): `totals category` and `spent Food` read straight from the hash table, with no rescan of the log.
  4. ![Error handling](demo/04-errors.png): loading `bad_rows.csv` reports each of the 7 bad rows by line number and keeps the 2 good ones.
  5. ![Tests passing](demo/05-tests.png): the full test suite, `44 passed, 0 failed`.
  6. ![AVL rebalance code](demo/06-avl-code.png): `DateTree::rebalance`, the rotations that keep the tree balanced on date-ordered input.
- **Reproducible run transcript:** [`demo/transcript.txt`](demo/transcript.txt). This is the exact output from running the commands in [`demo/demo_commands.txt`](demo/demo_commands.txt):
  ```
  ./spendlog sample_data/purchases.csv < demo/demo_commands.txt
    On Windows PowerShell: Get-Content demo\demo_commands.txt | .\spendlog.exe sample_data\purchases.csv
  ```
  It shows `help`, `totals category`, `spent Food`, the Dec 1–15 range, `top 5`, an `add` that changes the Groceries total, error handling for a backwards range, Feb 30 and `bad_rows.csv`, and `stats`.

## 8. Complexity, Tradeoffs, and Limitations

**Input sizes:**
- *n* = number of purchases in the log.
- *k* = number of matches in a range query.
- *N* = how many results `top` returns.
- *c* = number of distinct categories or stores.

| Operation | Time | Extra space |
|---|---|---|
| `add` (both hash tables + tree insert) | O(1) average for the hash tables, O(log *n*) for the AVL insert | One hash node per *new* key, one tree node per purchase |
| `totals` | O(*c*²) for the display sort (*c* is small) | O(*c*) copy of the entries |
| `spent NAME` | O(1) average | none |
| **`range FROM TO`** | **O(log *n* + *k*)** | O(*k*) result vector, plus O(log *n*) recursion stack |
| `top N` | O(*n*) build + O(*N* log *n*) takes | O(*n*) copy of the purchases |

**The main operation: the date-range query.** The AVL tree's height is at most about 1.44 log₂ *n*. `collect` only enters a subtree if it could hold dates in the range. So the work is one root-to-leaf path on each side of the range, O(log *n*), plus each of the *k* matching nodes. Space is the result vector plus a recursion stack as deep as the tree.

**Alternative design.** I could keep the purchases in a vector sorted by date and use two binary searches to find the start and end of the range. That's also O(log *n* + *k*) for a query, and simpler. But every new purchase dated in the middle would need an O(*n*) shift to insert. The AVL tree keeps inserts at O(log *n*), which fits a log that keeps growing. For *top N*, sorting everything would cost O(*n* log *n*). The heap does better when *N* is much smaller than *n*.

**Limitations:**
- There's no delete or edit, and added purchases aren't written back to disk.
- Store and category names are case-sensitive and must not contain commas. The CSV parser doesn't handle quoted fields.
- `top` copies the whole log each time. For a very large log, a persistent heap or a fixed-size min-heap of size *N* would use less memory.
- The hash tables only grow. There's no shrink.

## 9. AI Use and Reflection

**Tool:** Claude (Anthropic).

**What it was used for:**
- Helping me put together the idea of my project and breakin down the steps I would need to master in order to get there.

**My decisions:**
- I chose the project: a spending log, instead of a book-rating log.
- I cut the first proposal down. It had six components (merge sort, an undo stack and a DP wishlist planner on top of the three I kept). I reduced it to three, so the scope was something I could finish and explain.
- I used my own spending habits as basis.

**What I accepted, changed or rejected:**
- I accepted the switch from a plain BST to an AVL tree after seeing why sorted CSV data would make a plain BST degenerate.
- I rejected the six-component version as too broad.

**How I verified it:**
- I built every milestone myself with `-Wall -Wextra -pedantic` and ran the commands at each step.
- I compared the outputs to the expected values, like $574.05 for Dec 1–15 and $673.91 for the top 5.
- I ran the 44-test suite.
- I fixed a few setup problems along the way:
  - Wrong file name capitalization that would break on Linux.
  - A test folder in the wrong place.
  - An empty test file.
  - A "Permission denied" build error caused by the old program still running.

**What I learned:** Since my CSV was already sorted by date, a plain BST would have turned into a linked list, so I learned that the order of the input matters as much as the data structure, and that AVL rotations fix it. I also learned how a hash table stays fast by doubling its buckets once it gets 75% full.

**What I still need to practice:** My main issue is comprehension upon first reading instructions, but after the first few steps with help, I seem to get it on my own.

## 10. Sources and Credits

- The sift-down and bottom-up heap build are adapted from the CIS 277 lesson *Heap Sort with Seven Numbers* and my Assignment 8 max-heap. I changed them to order purchases by amount, then date, then ID.
- The chaining hash table builds on the CIS 277 *Dictionary ADT and Hashing* unit (Assignment 6).
- The BST insert and traversal build on the CIS 277 *Binary Search Trees* lesson (Assignment 4). AVL rotations are a standard textbook algorithm.
- FNV-1a hash: Fowler–Noll–Vo, a public-domain hash function.
- The sample data is made up for this project and contains no real account information.
- AI assistance: Claude (Anthropic), as described above.