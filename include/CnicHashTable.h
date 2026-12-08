// CnicHashTable.h - hash table with separate chaining, keyed by 13-digit CNIC.
// It only points to guests (the AVL tree owns them). When the load factor
// passes 0.75 the table rehashes to the next prime after twice its size.
#ifndef CNICHASHTABLE_H
#define CNICHASHTABLE_H

#include "Utils.h"
#include "Guest.h"

class HashNode {
public:
    string cnic;
    Guest* guest;
    HashNode* next;
    HashNode(const string& c, Guest* g) : cnic(c), guest(g), next(nullptr) {}
};

class CnicHashTable {
private:
    HashNode** buckets;
    int tableSize, count, rehashes;

    int hashOf(const string& cnic) const;
    void rehash();
    void freeNodes();                      // deletes the chain nodes only

public:
    CnicHashTable();
    ~CnicHashTable();
    CnicHashTable(const CnicHashTable&) = delete;
    CnicHashTable& operator=(const CnicHashTable&) = delete;

    bool insert(const string& cnic, Guest* g);   // false on duplicate CNIC
    Guest* find(const string& cnic, long long* comparisons = nullptr) const;
    bool remove(const string& cnic);             // unlinks the hash node only
    void clear();                                // back to the starting size

    int getTableSize() const;
    int getCount() const;
    int getRehashes() const;
    int longestChain() const;
};

#endif
