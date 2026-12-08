// GuestAVL.h - AVL tree of guests keyed by guest ID. It owns the Guest objects.
#ifndef GUESTAVL_H
#define GUESTAVL_H

#include <fstream>
#include "Utils.h"
#include "Guest.h"

class AVLNode {
public:
    Guest* data;
    AVLNode *left, *right;
    int height;
    AVLNode(Guest* g) : data(g), left(nullptr), right(nullptr), height(1) {}
};

class GuestAVL {
private:
    AVLNode* root;
    int count;

    static int h(AVLNode* n);
    static int bigger(int a, int b);
    static void update(AVLNode* n);
    AVLNode* rotateRight(AVLNode* y);
    AVLNode* rotateLeft(AVLNode* x);
    AVLNode* rebalance(AVLNode* n);
    AVLNode* insertNode(AVLNode* n, Guest* g, bool& ok);
    AVLNode* removeNode(AVLNode* n, int id, bool deleteGuest, bool& removed);
    void destroy(AVLNode* n);
    void inorderNode(AVLNode* n, string& text, int& printed, int limit) const;
    void collectNode(AVLNode* n, Guest** out, int& filled, int cap) const;
    void saveNode(AVLNode* n, ofstream& out) const;

public:
    GuestAVL();
    ~GuestAVL();
    GuestAVL(const GuestAVL&) = delete;
    GuestAVL& operator=(const GuestAVL&) = delete;

    bool insert(Guest* g);                 // false if the ID already exists
    Guest* search(int id, long long* comparisons = nullptr) const;
    bool remove(int id);                   // deletes the node AND the guest
    void clear();                          // deletes every node and guest

    string inorder(int limit = 0) const;   // sorted by ID; limit 0 = all
    string levelOrder(int maxShownLevels) const;   // uses Queue<AVLNode*>
    int collect(Guest** out, int cap) const;       // guests sorted by ID
    void saveTo(ofstream& out) const;      // every guest, sorted by ID
    int getHeight() const;
    int getCount() const;
};

#endif
