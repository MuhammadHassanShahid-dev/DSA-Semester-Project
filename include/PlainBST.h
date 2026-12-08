// PlainBST.h - small UNBALANCED binary search tree of integer keys.
// Used only by the benchmark to show what happens to the guest tree if it
// were not balanced (sorted IDs make it a long chain).
#ifndef PLAINBST_H
#define PLAINBST_H

class PlainNode {
public:
    int key;
    PlainNode *left, *right;
    PlainNode(int k) : key(k), left(nullptr), right(nullptr) {}
};

class PlainBST {
private:
    PlainNode* root;

public:
    PlainBST();
    ~PlainBST();
    PlainBST(const PlainBST&) = delete;
    PlainBST& operator=(const PlainBST&) = delete;

    void insert(int key);
    bool search(int key, long long& comparisons) const;
    int height() const;                    // counted level by level (queue)
};

#endif
