// RoomHeap.h - array based min-heap of room numbers (one heap per room type).
// The lowest room number is always on top, so it is tried first on booking.
#ifndef ROOMHEAP_H
#define ROOMHEAP_H

class RoomHeap {
private:
    int* data;
    int size, capacity;

    void grow();                           // double the array
    void siftUp(int i);
    void siftDown(int i);

public:
    RoomHeap();
    ~RoomHeap();
    RoomHeap(const RoomHeap&) = delete;
    RoomHeap& operator=(const RoomHeap&) = delete;

    bool isEmpty() const;
    int getSize() const;
    int peekMin() const;                   // -1 when empty
    void push(int roomNumber);
    int pop();                             // -1 when empty
};

#endif
