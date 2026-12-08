// Queue.h - generic linked queue (front and rear), first in first out.
// Used for the housekeeping requests and for level-order tree printing.
#ifndef QUEUE_H
#define QUEUE_H

template <typename T>
class QueueNode {
public:
    T data;
    QueueNode* next;
    QueueNode(const T& d) : data(d), next(nullptr) {}
};

template <typename T>
class Queue {
private:
    QueueNode<T>* front;
    QueueNode<T>* rear;
    int size;

public:
    Queue() : front(nullptr), rear(nullptr), size(0) {}
    ~Queue() { clear(); }
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void enqueue(const T& value) {         // add at the rear: O(1)
        QueueNode<T>* node = new QueueNode<T>(value);
        if (rear) rear->next = node;
        else front = node;
        rear = node;
        size++;
    }

    bool dequeue(T& out) {                 // remove from the front: O(1)
        if (!front) return false;
        QueueNode<T>* old = front;
        out = old->data;
        front = front->next;
        if (!front) rear = nullptr;
        delete old;
        size--;
        return true;
    }

    bool peekFront(T& out) const {
        if (!front) return false;
        out = front->data;
        return true;
    }

    bool isEmpty() const { return front == nullptr; }
    int getSize() const { return size; }

    void clear() {                         // delete every node
        while (front) {
            QueueNode<T>* old = front;
            front = front->next;
            delete old;
        }
        rear = nullptr;
        size = 0;
    }
};

#endif
