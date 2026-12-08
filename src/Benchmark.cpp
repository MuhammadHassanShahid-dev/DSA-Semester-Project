// Benchmark.cpp - 100 queries each: hash vs linear CNIC search, interval tree
// vs linear overlap check, AVL tree vs plain BST (comparisons and time).
#include <cstdlib>
#include <ctime>
#include "HotelManager.h"

static const int QUERIES = 100;            // at least 50 required
static const int REPEATS = 200;            // rounds used only for the timing

static double perQuery(double seconds) {   // microseconds per query
    return seconds * 1000000.0 / ((double)QUERIES * REPEATS);
}

void HotelManager::runBenchmark() {
    int n = guests.getCount();
    if (n < 2) {
        cout << "  Not enough guests. Generate or load guests first "
             << "(Data menu, option 4 or 2).\n";
        return;
    }
    srand(12345);                          // same queries on every run
    Guest** all = new Guest*[n];
    guests.collect(all, n);                // sorted by guest ID
    volatile long long sink = 0;           // keeps the timed loops alive

    cout << "\n===== BENCHMARK (" << QUERIES << " queries each, " << n
         << " guests) =====\n";

    // ---- 1. find a guest by CNIC: hash table vs linear scan ----
    string* cnics = new string[QUERIES];
    for (int q = 0; q < QUERIES; q++) cnics[q] = all[rand() % n]->getCnic();

    long long hashCmp = 0, linCmp = 0;
    for (int q = 0; q < QUERIES; q++) {
        cnicIndex.find(cnics[q], &hashCmp);
        for (int i = 0; i < n; i++) {
            linCmp++;
            if (all[i]->getCnic() == cnics[q]) break;
        }
    }
    clock_t t0 = clock();
    for (int r = 0; r < REPEATS; r++)
        for (int q = 0; q < QUERIES; q++)
            if (cnicIndex.find(cnics[q])) sink = sink + 1;
    double hashTime = (double)(clock() - t0) / CLOCKS_PER_SEC;
    t0 = clock();
    for (int r = 0; r < REPEATS; r++)
        for (int q = 0; q < QUERIES; q++)
            for (int i = 0; i < n; i++)
                if (all[i]->getCnic() == cnics[q]) { sink = sink + 1; break; }
    double linTime = (double)(clock() - t0) / CLOCKS_PER_SEC;
    delete[] cnics;

    cout << "\n1) Find guest by CNIC\n"
         << "   Hash table : " << fixedNum(hashCmp / (double)QUERIES, 2)
         << " comparisons per query, " << fixedNum(perQuery(hashTime), 3)
         << " us per query\n"
         << "   Linear scan: " << fixedNum(linCmp / (double)QUERIES, 2)
         << " comparisons per query, " << fixedNum(perQuery(linTime), 3)
         << " us per query\n";

    // ---- 2. overlap check in the busiest room: interval tree vs linear ----
    RoomNode* busiest = rooms.getHead();
    for (RoomNode* r = rooms.getHead(); r; r = r->next)
        if (r->stays.getCount() > busiest->stays.getCount()) busiest = r;
    if (busiest->stays.getCount() == 0) {
        cout << "\n2) Overlap check: no bookings yet, skipped.\n";
    } else {
        int* starts = new int[QUERIES];
        int* ends = new int[QUERIES];
        for (int q = 0; q < QUERIES; q++) {
            starts[q] = today() + rand() % 330;
            ends[q] = starts[q] + 1 + rand() % 7;
        }
        long long treeNodes = 0, linNodes = 0;
        int differences = 0;
        for (int q = 0; q < QUERIES; q++) {
            IntervalNode* a = busiest->stays.findOverlap(starts[q], ends[q], &treeNodes);
            IntervalNode* b = busiest->stays.linearOverlap(starts[q], ends[q], linNodes);
            if ((a == nullptr) != (b == nullptr)) differences++;
        }
        t0 = clock();
        for (int r = 0; r < REPEATS; r++)
            for (int q = 0; q < QUERIES; q++)
                if (busiest->stays.findOverlap(starts[q], ends[q])) sink = sink + 1;
        double treeTime = (double)(clock() - t0) / CLOCKS_PER_SEC;
        t0 = clock();
        for (int r = 0; r < REPEATS; r++)
            for (int q = 0; q < QUERIES; q++) {
                long long unused = 0;
                if (busiest->stays.linearOverlap(starts[q], ends[q], unused))
                    sink = sink + 1;
            }
        double linTime2 = (double)(clock() - t0) / CLOCKS_PER_SEC;
        delete[] starts;
        delete[] ends;

        cout << "\n2) Overlap check (room " << busiest->roomNumber << ", "
             << busiest->stays.getCount() << " bookings)\n"
             << "   Interval tree: " << fixedNum(treeNodes / (double)QUERIES, 2)
             << " nodes per query, " << fixedNum(perQuery(treeTime), 3)
             << " us per query\n"
             << "   Linear check : " << fixedNum(linNodes / (double)QUERIES, 2)
             << " nodes per query, " << fixedNum(perQuery(linTime2), 3)
             << " us per query\n"
             << "   Both methods gave the same answer in "
             << QUERIES - differences << " of " << QUERIES << " queries.\n";
    }

    // ---- 3. guest search on sorted IDs: AVL tree vs plain BST ----
    PlainBST plain;
    for (int i = 0; i < n; i++) plain.insert(all[i]->getID());   // sorted keys
    long long avlCmp = 0, bstCmp = 0;
    for (int q = 0; q < QUERIES; q++) {
        int id = all[rand() % n]->getID();
        guests.search(id, &avlCmp);
        plain.search(id, bstCmp);
    }
    cout << "\n3) Guest search with IDs inserted in sorted order\n"
         << "   AVL tree : height " << guests.getHeight() << ", "
         << fixedNum(avlCmp / (double)QUERIES, 2) << " comparisons per query\n"
         << "   Plain BST: height " << plain.height() << ", "
         << fixedNum(bstCmp / (double)QUERIES, 2) << " comparisons per query\n";

    delete[] all;
}
