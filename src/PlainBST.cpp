// PlainBST.cpp
#include "PlainBST.h"
#include "Queue.h"

PlainBST::PlainBST() : root(nullptr) {}

// Free the nodes level by level so a long chain cannot overflow the stack
PlainBST::~PlainBST() {
    Queue<PlainNode*> q;
    if (root) q.enqueue(root);
    PlainNode* n = nullptr;
    while (q.dequeue(n)) {
        if (n->left) q.enqueue(n->left);
        if (n->right) q.enqueue(n->right);
        delete n;
    }
}

void PlainBST::insert(int key) {
    PlainNode* node = new PlainNode(key);
    if (!root) { root = node; return; }
    PlainNode* cur = root;
    while (true) {
        if (key < cur->key) {
            if (!cur->left) { cur->left = node; return; }
            cur = cur->left;
        } else {
            if (!cur->right) { cur->right = node; return; }
            cur = cur->right;
        }
    }
}

bool PlainBST::search(int key, long long& comparisons) const {
    PlainNode* cur = root;
    while (cur) {
        comparisons++;
        if (key == cur->key) return true;
        cur = (key < cur->key) ? cur->left : cur->right;
    }
    return false;
}

int PlainBST::height() const {
    if (!root) return 0;
    Queue<PlainNode*> q;
    q.enqueue(root);
    int levels = 0;
    while (!q.isEmpty()) {
        int n = q.getSize();
        for (int i = 0; i < n; i++) {
            PlainNode* node = nullptr;
            q.dequeue(node);
            if (node->left) q.enqueue(node->left);
            if (node->right) q.enqueue(node->right);
        }
        levels++;
    }
    return levels;
}
