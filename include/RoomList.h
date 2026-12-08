// RoomList.h - singly linked list of rooms; every room owns an interval tree
// holding its booked stays.
#ifndef ROOMLIST_H
#define ROOMLIST_H

#include "Utils.h"
#include "IntervalTree.h"

class RoomNode {
public:
    int roomNumber;
    string roomType;
    double ratePerNight;
    IntervalTree stays;                    // booked day ranges of this room
    RoomNode* next;
    RoomNode(int num, const string& type, double rate)
        : roomNumber(num), roomType(type), ratePerNight(rate), next(nullptr) {}
};

class RoomList {
private:
    RoomNode *head, *tail;
    int count;

public:
    RoomList();
    ~RoomList();
    RoomList(const RoomList&) = delete;
    RoomList& operator=(const RoomList&) = delete;

    void addRoom(int num, const string& type, double rate);   // O(1) at tail
    RoomNode* findRoom(int num) const;
    RoomNode* getHead() const;
    int getCount() const;
    int bookedRoomCount() const;           // rooms with at least 1 booking
    void clearAllStays();                  // empty every room's interval tree

    string summaryText() const;            // one line per room
    string roomDetailText(const RoomNode* room, int from, int to) const;
    string availabilityText(int in, int out) const;
};

#endif
