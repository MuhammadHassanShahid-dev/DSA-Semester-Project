// HousekeepingQueue.h - housekeeping requests served first come, first served.
#ifndef HOUSEKEEPINGQUEUE_H
#define HOUSEKEEPINGQUEUE_H

#include <fstream>
#include "Utils.h"
#include "Queue.h"

class HousekeepingRequest {
public:
    int roomNumber;
    string requestType;                    // Cleaning, Towels, Maintenance
    int day;                               // day number when it was requested
    HousekeepingRequest() : roomNumber(0), day(0) {}
    HousekeepingRequest(int room, const string& type, int d)
        : roomNumber(room), requestType(type), day(d) {}
};

class HousekeepingQueue {
private:
    Queue<HousekeepingRequest> requests;

public:
    void addRequest(int room, const string& type, int day);
    bool serveNext(HousekeepingRequest& served);   // false if the queue is empty
    int getCount() const;
    string text();                                 // order is kept unchanged
    void saveTo(ofstream& out);                    // order is kept unchanged
    void clear();
};

#endif
