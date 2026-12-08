// RoomHeap.cpp
#include "RoomHeap.h"

RoomHeap::RoomHeap() : data(new int[8]), size(0), capacity(8) {}
RoomHeap::~RoomHeap() { delete[] data; }

void RoomHeap::grow() {
    int* bigger = new int[capacity * 2];
    for (int i = 0; i < size; i++) bigger[i] = data[i];
    delete[] data;
    data = bigger;
    capacity *= 2;
}

void RoomHeap::siftUp(int i) {
    while (i > 0) {
        int p = (i - 1) / 2;
        if (data[p] <= data[i]) break;
        int t = data[p]; data[p] = data[i]; data[i] = t;
        i = p;
    }
}

void RoomHeap::siftDown(int i) {
    while (true) {
        int l = 2 * i + 1, r = 2 * i + 2, smallest = i;
        if (l < size && data[l] < data[smallest]) smallest = l;
        if (r < size && data[r] < data[smallest]) smallest = r;
        if (smallest == i) break;
        int t = data[i]; data[i] = data[smallest]; data[smallest] = t;
        i = smallest;
    }
}

bool RoomHeap::isEmpty() const { return size == 0; }
int RoomHeap::getSize() const { return size; }
int RoomHeap::peekMin() const { return size ? data[0] : -1; }

void RoomHeap::push(int roomNumber) {
    if (size == capacity) grow();
    data[size] = roomNumber;
    siftUp(size);
    size++;
}

int RoomHeap::pop() {
    if (size == 0) return -1;
    int top = data[0];
    data[0] = data[--size];
    siftDown(0);
    return top;
}
