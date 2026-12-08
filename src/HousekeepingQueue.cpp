// HousekeepingQueue.cpp
#include "HousekeepingQueue.h"

void HousekeepingQueue::addRequest(int room, const string& type, int day) {
    requests.enqueue(HousekeepingRequest(room, type, day));
}

bool HousekeepingQueue::serveNext(HousekeepingRequest& served) {
    return requests.dequeue(served);
}

int HousekeepingQueue::getCount() const { return requests.getSize(); }

// Take every request off the front and put it back at the rear:
// after one full turn the order is exactly the same again.
string HousekeepingQueue::text() {
    if (requests.isEmpty()) return "  (no housekeeping requests waiting)\n";
    string s;
    int n = requests.getSize();
    for (int i = 0; i < n; i++) {
        HousekeepingRequest r;
        requests.dequeue(r);
        s += "  " + to_string(i + 1) + ". Room " + to_string(r.roomNumber) +
             " | " + r.requestType + " | requested " + dateString(r.day) + "\n";
        requests.enqueue(r);
    }
    return s;
}

void HousekeepingQueue::saveTo(ofstream& out) {
    int n = requests.getSize();
    for (int i = 0; i < n; i++) {
        HousekeepingRequest r;
        requests.dequeue(r);
        out << "H " << r.roomNumber << "|" << r.requestType << "|" << r.day << "\n";
        requests.enqueue(r);
    }
}

void HousekeepingQueue::clear() { requests.clear(); }
