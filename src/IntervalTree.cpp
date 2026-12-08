// IntervalTree.cpp
#include "IntervalTree.h"

IntervalTree::IntervalTree() : root(nullptr), count(0) {}
IntervalTree::~IntervalTree() { destroy(root); }

int IntervalTree::h(IntervalNode* n) { return n ? n->height : 0; }
int IntervalTree::bigger(int a, int b) { return a > b ? a : b; }

// Recompute height and maxEnd from the children
void IntervalTree::updateNode(IntervalNode* n) {
    n->height = 1 + bigger(h(n->left), h(n->right));
    int m = n->checkOut;
    if (n->left && n->left->maxEnd > m) m = n->left->maxEnd;
    if (n->right && n->right->maxEnd > m) m = n->right->maxEnd;
    n->maxEnd = m;
}

IntervalNode* IntervalTree::rotateRight(IntervalNode* y) {
    IntervalNode* x = y->left;
    y->left = x->right;
    x->right = y;
    updateNode(y);                         // lower node first
    updateNode(x);
    return x;
}

IntervalNode* IntervalTree::rotateLeft(IntervalNode* x) {
    IntervalNode* y = x->right;
    x->right = y->left;
    y->left = x;
    updateNode(x);
    updateNode(y);
    return y;
}

// Fix height/maxEnd of n and rotate if it is out of balance (LL, LR, RR, RL)
IntervalNode* IntervalTree::rebalance(IntervalNode* n) {
    updateNode(n);
    int balance = h(n->left) - h(n->right);
    if (balance > 1) {
        if (h(n->left->left) < h(n->left->right))
            n->left = rotateLeft(n->left);                // LR
        return rotateRight(n);                            // LL
    }
    if (balance < -1) {
        if (h(n->right->right) < h(n->right->left))
            n->right = rotateRight(n->right);             // RL
        return rotateLeft(n);                             // RR
    }
    return n;
}

IntervalNode* IntervalTree::insertNode(IntervalNode* n, int in, int out, int id) {
    if (!n) {
        count++;
        return new IntervalNode(in, out, id);
    }
    if (in < n->checkIn) n->left = insertNode(n->left, in, out, id);
    else                 n->right = insertNode(n->right, in, out, id);
    return rebalance(n);
}

// Delete the node whose checkIn is 'in' (leaf, one child or two children)
IntervalNode* IntervalTree::removeNode(IntervalNode* n, int in, bool& removed) {
    if (!n) return nullptr;
    if (in < n->checkIn) n->left = removeNode(n->left, in, removed);
    else if (in > n->checkIn) n->right = removeNode(n->right, in, removed);
    else {
        removed = true;
        if (!n->left || !n->right) {       // 0 or 1 child: relink, then delete
            IntervalNode* child = n->left ? n->left : n->right;
            delete n;
            count--;
            return child;
        }
        IntervalNode* s = n->right;        // two children: inorder successor
        while (s->left) s = s->left;
        n->checkIn = s->checkIn;
        n->checkOut = s->checkOut;
        n->bookingID = s->bookingID;
        bool dummy = false;
        n->right = removeNode(n->right, s->checkIn, dummy);
    }
    return rebalance(n);
}

void IntervalTree::destroy(IntervalNode* n) {   // post-order: children first
    if (!n) return;
    destroy(n->left);
    destroy(n->right);
    delete n;
}

void IntervalTree::insert(int in, int out, int id) {
    root = insertNode(root, in, out, id);
}

bool IntervalTree::remove(int in) {
    bool removed = false;
    root = removeNode(root, in, removed);
    return removed;
}

void IntervalTree::clear() {
    destroy(root);
    root = nullptr;
    count = 0;
}

IntervalNode* IntervalTree::findOverlap(int in, int out, long long* visited) const {
    IntervalNode* cur = root;
    while (cur) {
        if (visited) (*visited)++;
        if (in < cur->checkOut && cur->checkIn < out) return cur;
        if (cur->left && cur->left->maxEnd > in) cur = cur->left;
        else cur = cur->right;
    }
    return nullptr;
}

void IntervalTree::linearNode(IntervalNode* n, int in, int out,
                              long long& visited, IntervalNode*& hit) const {
    if (!n || hit) return;
    visited++;
    if (in < n->checkOut && n->checkIn < out) { hit = n; return; }
    linearNode(n->left, in, out, visited, hit);
    linearNode(n->right, in, out, visited, hit);
}

IntervalNode* IntervalTree::linearOverlap(int in, int out, long long& visited) const {
    IntervalNode* hit = nullptr;
    linearNode(root, in, out, visited, hit);
    return hit;
}

bool IntervalTree::isFree(int in, int out) const {
    return findOverlap(in, out) == nullptr;
}

int IntervalTree::getCount() const { return count; }

void IntervalTree::bookedNode(IntervalNode* n, string& text) const {  // in date order
    if (!n) return;
    bookedNode(n->left, text);
    int nights = n->checkOut - n->checkIn;
    text += "    #" + to_string(n->bookingID) + "  " +
            dateString(n->checkIn) + " -> " + dateString(n->checkOut) +
            " (" + to_string(nights) + " night" + (nights == 1 ? "" : "s") +
            ")\n";
    bookedNode(n->right, text);
}

string IntervalTree::bookedText() const {
    string text;
    bookedNode(root, text);
    return text;
}

// Walk bookings in date order; each gap before a booking is free time
void IntervalTree::gapsNode(IntervalNode* n, int& cursor, int to, string& text) const {
    if (!n) return;
    gapsNode(n->left, cursor, to, text);
    int end = n->checkIn < to ? n->checkIn : to;
    if (end > cursor) text += periodText(cursor, end);
    if (n->checkOut > cursor) cursor = n->checkOut;
    gapsNode(n->right, cursor, to, text);
}

string IntervalTree::freePeriods(int from, int to) const {
    string text;
    int cursor = from;
    gapsNode(root, cursor, to, text);
    if (cursor < to) text += periodText(cursor, to);
    return text;
}
