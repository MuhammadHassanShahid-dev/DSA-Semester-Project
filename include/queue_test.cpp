#include <iostream>
#include "Queue.h"
using namespace std;

int main() {
    Queue<int> q;

    cout << "Initially empty: " << q.isEmpty() << endl;

    q.enqueue(10);
    q.enqueue(20);
    q.enqueue(30);

    cout << "Queue size: " << q.getSize() << endl;

    int value;
    while (q.dequeue(value)) {
        cout << "Removed: " << value << endl;
    }

    cout << "Empty after removal: " << q.isEmpty() << endl;

    return 0;
}