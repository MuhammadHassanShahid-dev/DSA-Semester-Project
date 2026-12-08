// CnicHashTable.cpp
#include "CnicHashTable.h"

static const int START_SIZE = 1009;        // prime
static const double MAX_LOAD = 0.75;

static bool isPrime(int n) {
    if (n < 2) return false;
    for (int i = 2; (long long)i * i <= n; i++)
        if (n % i == 0) return false;
    return true;
}

static int nextPrime(int n) {
    while (!isPrime(n)) n++;
    return n;
}

CnicHashTable::CnicHashTable() : tableSize(START_SIZE), count(0), rehashes(0) {
    buckets = new HashNode*[tableSize];
    for (int i = 0; i < tableSize; i++) buckets[i] = nullptr;
}

CnicHashTable::~CnicHashTable() {
    freeNodes();
    delete[] buckets;
}

// h = (h * 31 + digit) mod tableSize over the CNIC digits
int CnicHashTable::hashOf(const string& cnic) const {
    long long hv = 0;
    for (size_t i = 0; i < cnic.length(); i++)
        hv = (hv * 31 + (cnic[i] - '0')) % tableSize;
    return (int)hv;
}

void CnicHashTable::freeNodes() {
    for (int i = 0; i < tableSize; i++) {
        HashNode* cur = buckets[i];
        while (cur) {
            HashNode* t = cur;
            cur = cur->next;
            delete t;
        }
        buckets[i] = nullptr;
    }
}

// Relink every existing node into a bigger array (no node is copied)
void CnicHashTable::rehash() {
    int oldSize = tableSize;
    HashNode** old = buckets;
    tableSize = nextPrime(oldSize * 2);
    buckets = new HashNode*[tableSize];
    for (int i = 0; i < tableSize; i++) buckets[i] = nullptr;
    for (int i = 0; i < oldSize; i++) {
        HashNode* cur = old[i];
        while (cur) {
            HashNode* nextNode = cur->next;
            int idx = hashOf(cur->cnic);
            cur->next = buckets[idx];
            buckets[idx] = cur;
            cur = nextNode;
        }
    }
    delete[] old;
    rehashes++;
}

bool CnicHashTable::insert(const string& cnic, Guest* g) {
    if (find(cnic)) return false;          // duplicate CNIC
    int idx = hashOf(cnic);
    HashNode* node = new HashNode(cnic, g);
    node->next = buckets[idx];
    buckets[idx] = node;
    count++;
    if ((double)count / tableSize > MAX_LOAD) rehash();
    return true;
}

Guest* CnicHashTable::find(const string& cnic, long long* comparisons) const {
    for (HashNode* cur = buckets[hashOf(cnic)]; cur; cur = cur->next) {
        if (comparisons) (*comparisons)++;
        if (cur->cnic == cnic) return cur->guest;
    }
    return nullptr;
}

bool CnicHashTable::remove(const string& cnic) {
    int idx = hashOf(cnic);
    HashNode* prev = nullptr;
    for (HashNode* cur = buckets[idx]; cur; prev = cur, cur = cur->next) {
        if (cur->cnic == cnic) {
            if (prev) prev->next = cur->next;      // relink first ...
            else buckets[idx] = cur->next;
            delete cur;                            // ... then delete the node
            count--;
            return true;
        }
    }
    return false;
}

void CnicHashTable::clear() {
    freeNodes();
    if (tableSize != START_SIZE) {         // go back to the starting size
        delete[] buckets;
        tableSize = START_SIZE;
        buckets = new HashNode*[tableSize];
        for (int i = 0; i < tableSize; i++) buckets[i] = nullptr;
    }
    count = 0;
    rehashes = 0;
}

int CnicHashTable::getTableSize() const { return tableSize; }
int CnicHashTable::getCount() const { return count; }
int CnicHashTable::getRehashes() const { return rehashes; }

int CnicHashTable::longestChain() const {
    int longest = 0;
    for (int i = 0; i < tableSize; i++) {
        int len = 0;
        for (HashNode* cur = buckets[i]; cur; cur = cur->next) len++;
        if (len > longest) longest = len;
    }
    return longest;
}
