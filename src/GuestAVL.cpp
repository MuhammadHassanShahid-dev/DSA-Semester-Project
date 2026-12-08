// GuestAVL.cpp
#include "GuestAVL.h"
#include "Queue.h"

GuestAVL::GuestAVL() : root(nullptr), count(0) {}
GuestAVL::~GuestAVL() { destroy(root); }

int GuestAVL::h(AVLNode* n) { return n ? n->height : 0; }
int GuestAVL::bigger(int a, int b) { return a > b ? a : b; }
void GuestAVL::update(AVLNode* n) { n->height = 1 + bigger(h(n->left), h(n->right)); }

AVLNode* GuestAVL::rotateRight(AVLNode* y) {
    AVLNode* x = y->left;
    y->left = x->right;
    x->right = y;
    update(y);
    update(x);
    return x;
}

AVLNode* GuestAVL::rotateLeft(AVLNode* x) {
    AVLNode* y = x->right;
    x->right = y->left;
    y->left = x;
    update(x);
    update(y);
    return y;
}

// Update the height and fix the four imbalance cases (LL, LR, RR, RL)
AVLNode* GuestAVL::rebalance(AVLNode* n) {
    update(n);
    int balance = h(n->left) - h(n->right);
    if (balance > 1) {                     // left heavy
        if (h(n->left->left) < h(n->left->right))
            n->left = rotateLeft(n->left);            // LR case
        return rotateRight(n);                        // LL case
    }
    if (balance < -1) {                    // right heavy
        if (h(n->right->right) < h(n->right->left))
            n->right = rotateRight(n->right);         // RL case
        return rotateLeft(n);                         // RR case
    }
    return n;
}

AVLNode* GuestAVL::insertNode(AVLNode* n, Guest* g, bool& ok) {
    if (!n) { count++; return new AVLNode(g); }
    int id = g->getID();
    if (id < n->data->getID()) n->left = insertNode(n->left, g, ok);
    else if (id > n->data->getID()) n->right = insertNode(n->right, g, ok);
    else { ok = false; return n; }
    return rebalance(n);
}

// Delete with 3 cases: leaf, one child, two children (inorder successor).
// deleteGuest is false only for the internal move of the successor's guest.
AVLNode* GuestAVL::removeNode(AVLNode* n, int id, bool deleteGuest, bool& removed) {
    if (!n) return nullptr;
    if (id < n->data->getID()) n->left = removeNode(n->left, id, deleteGuest, removed);
    else if (id > n->data->getID()) n->right = removeNode(n->right, id, deleteGuest, removed);
    else {
        removed = true;
        if (!n->left || !n->right) {       // leaf or one child
            AVLNode* child = n->left ? n->left : n->right;
            if (deleteGuest) delete n->data;
            delete n;
            count--;
            return child;
        }
        AVLNode* s = n->right;             // two children: smallest of right side
        while (s->left) s = s->left;
        if (deleteGuest) delete n->data;
        n->data = s->data;                 // successor's guest moves up
        n->right = removeNode(n->right, s->data->getID(), false, removed);
    }
    return rebalance(n);
}

void GuestAVL::destroy(AVLNode* n) {       // post-order, also deletes guests
    if (!n) return;
    destroy(n->left);
    destroy(n->right);
    delete n->data;
    delete n;
}

bool GuestAVL::insert(Guest* g) {
    bool ok = true;
    root = insertNode(root, g, ok);
    return ok;
}

Guest* GuestAVL::search(int id, long long* comparisons) const {
    AVLNode* cur = root;
    while (cur) {
        if (comparisons) (*comparisons)++;
        if (id == cur->data->getID()) return cur->data;
        cur = (id < cur->data->getID()) ? cur->left : cur->right;
    }
    return nullptr;
}

bool GuestAVL::remove(int id) {
    bool removed = false;
    root = removeNode(root, id, true, removed);
    return removed;
}

void GuestAVL::clear() {
    destroy(root);
    root = nullptr;
    count = 0;
}

void GuestAVL::inorderNode(AVLNode* n, string& text, int& printed, int limit) const {
    if (!n || (limit > 0 && printed >= limit)) return;
    inorderNode(n->left, text, printed, limit);
    if (limit > 0 && printed >= limit) return;
    text += n->data->info() + "\n";
    printed++;
    inorderNode(n->right, text, printed, limit);
}

string GuestAVL::inorder(int limit) const {
    string text;
    int printed = 0;
    inorderNode(root, text, printed, limit);
    return text;
}

// Level by level with a queue. Levels deeper than maxShownLevels only show
// how many guests they hold (a full level can have hundreds of guests).
string GuestAVL::levelOrder(int maxShownLevels) const {
    if (!root) return "  (tree is empty)\n";
    string text;
    Queue<AVLNode*> q;
    q.enqueue(root);
    int level = 0;
    while (!q.isEmpty()) {
        int n = q.getSize();
        bool show = level < maxShownLevels;
        text += "  Level " + to_string(level) + " (" + to_string(n) +
                (n == 1 ? " guest)" : " guests)") + (show ? ": " : "\n");
        for (int i = 0; i < n; i++) {
            AVLNode* node = nullptr;
            q.dequeue(node);
            if (show) text += "[" + to_string(node->data->getID()) + " " +
                              node->data->getName() + "] ";
            if (node->left) q.enqueue(node->left);
            if (node->right) q.enqueue(node->right);
        }
        if (show) text += "\n";
        level++;
    }
    return text;
}

void GuestAVL::collectNode(AVLNode* n, Guest** out, int& filled, int cap) const {
    if (!n || filled >= cap) return;
    collectNode(n->left, out, filled, cap);
    if (filled < cap) out[filled++] = n->data;
    collectNode(n->right, out, filled, cap);
}

int GuestAVL::collect(Guest** out, int cap) const {
    int filled = 0;
    collectNode(root, out, filled, cap);
    return filled;
}

void GuestAVL::saveNode(AVLNode* n, ofstream& out) const {
    if (!n) return;
    saveNode(n->left, out);
    n->data->saveTo(out);
    saveNode(n->right, out);
}

void GuestAVL::saveTo(ofstream& out) const { saveNode(root, out); }

int GuestAVL::getHeight() const { return h(root); }
int GuestAVL::getCount() const { return count; }
