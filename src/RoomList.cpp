// RoomList.cpp
#include "RoomList.h"

RoomList::RoomList() : head(nullptr), tail(nullptr), count(0) {}

RoomList::~RoomList() {
    while (head) {
        RoomNode* temp = head;
        head = head->next;
        delete temp;                       // also frees the room's tree
    }
}

void RoomList::addRoom(int num, const string& type, double rate) {
    RoomNode* node = new RoomNode(num, type, rate);
    if (!head) head = tail = node;
    else { tail->next = node; tail = node; }
    count++;
}

RoomNode* RoomList::findRoom(int num) const {
    for (RoomNode* cur = head; cur; cur = cur->next)
        if (cur->roomNumber == num) return cur;
    return nullptr;
}

RoomNode* RoomList::getHead() const { return head; }
int RoomList::getCount() const { return count; }

int RoomList::bookedRoomCount() const {
    int n = 0;
    for (RoomNode* c = head; c; c = c->next)
        if (c->stays.getCount() > 0) n++;
    return n;
}

void RoomList::clearAllStays() {
    for (RoomNode* c = head; c; c = c->next) c->stays.clear();
}

// One line per room with its number of bookings
string RoomList::summaryText() const {
    string text;
    for (RoomNode* c = head; c; c = c->next)
        text += "Room " + to_string(c->roomNumber) + " | " +
                pad(c->roomType, 15) + "| " + pad(money(c->ratePerNight), 9) +
                "per night | bookings: " + to_string(c->stays.getCount()) + "\n";
    return text;
}

// Bookings and free periods of one room between from and to
string RoomList::roomDetailText(const RoomNode* room, int from, int to) const {
    string text = "\nRoom " + to_string(room->roomNumber) + " | " +
                  room->roomType + " | " + money(room->ratePerNight) +
                  " per night\n";
    string booked = room->stays.bookedText();
    text += "  Booked:\n" + (booked.empty() ? string("    none\n") : booked);
    string freeText = room->stays.freePeriods(from, to);
    text += "  Free:\n" + (freeText.empty() ? string("    none\n") : freeText);
    return text;
}

// One line per room: FREE, or the booking it clashes with
string RoomList::availabilityText(int in, int out) const {
    string text;
    for (RoomNode* c = head; c; c = c->next) {
        text += "Room " + to_string(c->roomNumber) + " | " +
                pad(c->roomType, 15) + "| ";
        IntervalNode* hit = c->stays.findOverlap(in, out);
        if (!hit) text += "FREE\n";
        else text += "booked (clashes with booking #" +
                     to_string(hit->bookingID) + ")\n";
    }
    return text;
}
