// IntervalTree.h - AVL-balanced BST keyed by checkIn; every node keeps
// maxEnd (largest checkOut in its subtree). Stays are half-open [in, out).
// One tree per room detects overlapping bookings in O(log n).
#ifndef INTERVALTREE_H
#define INTERVALTREE_H

#include "Utils.h"

class IntervalNode {
public:
    int checkIn, checkOut, maxEnd, bookingID, height;
    IntervalNode *left, *right;
    IntervalNode(int in, int out, int id)
        : checkIn(in), checkOut(out), maxEnd(out), bookingID(id),
          height(1), left(nullptr), right(nullptr) {}
};

class IntervalTree {
private:
    IntervalNode* root;
    int count;

    static int h(IntervalNode* n);
    static int bigger(int a, int b);
    void updateNode(IntervalNode* n);              // height + maxEnd
    IntervalNode* rotateRight(IntervalNode* y);
    IntervalNode* rotateLeft(IntervalNode* x);
    IntervalNode* rebalance(IntervalNode* n);
    IntervalNode* insertNode(IntervalNode* n, int in, int out, int id);
    IntervalNode* removeNode(IntervalNode* n, int in, bool& removed);
    void destroy(IntervalNode* n);
    void bookedNode(IntervalNode* n, string& text) const;
    void gapsNode(IntervalNode* n, int& cursor, int to, string& text) const;
    void linearNode(IntervalNode* n, int in, int out, long long& visited,
                    IntervalNode*& hit) const;

public:
    IntervalTree();
    ~IntervalTree();
    IntervalTree(const IntervalTree&) = delete;             // single owner
    IntervalTree& operator=(const IntervalTree&) = delete;

    void insert(int in, int out, int id);
    bool remove(int in);                    // by check-in day; true if found
    void clear();

    // Any booking overlapping [in, out), or nullptr. One path: O(log n).
    // 'visited' (optional) counts the nodes looked at.
    IntervalNode* findOverlap(int in, int out, long long* visited = nullptr) const;
    // Same question answered by scanning every node (benchmark only)
    IntervalNode* linearOverlap(int in, int out, long long& visited) const;
    bool isFree(int in, int out) const;
    int getCount() const;

    string bookedText() const;                      // bookings in date order
    string freePeriods(int from, int to) const;     // gaps between bookings
};

#endif
