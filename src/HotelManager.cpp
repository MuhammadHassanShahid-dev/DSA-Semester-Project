// HotelManager.cpp - rooms, guests and the booking operations
#include "HotelManager.h"

// The 35 rooms: 101-115 Basic, 201-210 Business Class,
// 301-308 Premium Class, 401-402 Premium Suite
void HotelManager::populateRooms(RoomList& list) {
    for (int t = 0; t < NUM_TYPES; t++)
        for (int i = 0; i < ROOMS_PER_TYPE[t]; i++)
            list.addRoom(FIRST_ROOM[t] + i, TYPE_NAMES[t], TYPE_RATES[t]);
}

HotelManager::HotelManager() : nextGuestID(1), nextBookingID(1) {
    populateRooms(rooms);
    for (int t = 0; t < NUM_TYPES; t++)
        for (int i = 0; i < ROOMS_PER_TYPE[t]; i++)
            heaps[t].push(FIRST_ROOM[t] + i);
}

// Returns nullptr if the CNIC is already registered
Guest* HotelManager::registerGuest(const string& name, const string& cnic,
                                   const string& phone) {
    Guest* g = new Guest(nextGuestID, name, cnic, phone);
    if (!cnicIndex.insert(cnic, g)) {
        delete g;
        return nullptr;
    }
    guests.insert(g);
    nextGuestID++;
    return g;
}

// Lowest-numbered free room of the type: pop room numbers from the heap
// (smallest first) and test each one with its interval tree. Every popped
// number is pushed back, so the heap always holds all rooms.
// Returns the room number, or -1 if the booking was rejected.
int HotelManager::bookRoom(Guest* g, int typeIdx, int checkInDay, int nights,
                           bool verbose) {
    int checkOutDay = checkInDay + nights;
    if (nights < 1 || checkInDay < today() || checkOutDay > windowEnd()) {
        if (verbose)
            cout << "  Stay must be between " << dateString(today()) << " and "
                 << dateString(windowEnd()) << ".\n";
        return -1;
    }

    RoomHeap& heap = heaps[typeIdx];
    int* parked = new int[heap.getSize()];   // numbers popped so far
    int parkedCount = 0, chosen = -1;
    while (!heap.isEmpty()) {
        int r = heap.pop();
        parked[parkedCount++] = r;
        RoomNode* room = rooms.findRoom(r);
        if (room && room->stays.isFree(checkInDay, checkOutDay)) {
            chosen = r;
            break;
        }
    }
    for (int i = 0; i < parkedCount; i++) heap.push(parked[i]);   // restore
    delete[] parked;

    if (chosen == -1) {
        if (verbose)
            cout << "  No " << TYPE_NAMES[typeIdx] << " room is free from "
                 << stamp(checkInDay) << " to " << stamp(checkOutDay)
                 << ". Booking rejected.\n";
        return -1;
    }

    RoomNode* room = rooms.findRoom(chosen);
    int id = nextBookingID++;
    double gross = nights * room->ratePerNight;
    double discount = (nights >= LONG_STAY_NIGHTS) ? gross * LONG_STAY_DISCOUNT : 0;

    room->stays.insert(checkInDay, checkOutDay, id);
    g->addStay(id, chosen, checkInDay, checkOutDay, gross, discount);
    g->addCharge("Room " + to_string(chosen) + ": " + to_string(nights) +
                 " night(s) x " + money(room->ratePerNight), gross, checkInDay);
    if (discount > 0)
        g->addCharge("Long-stay discount 10% (booking #" + to_string(id) + ")",
                     -discount, checkInDay);

    if (verbose) {
        cout << "  Booked " << TYPE_NAMES[typeIdx] << " room " << chosen
             << " for " << g->getName() << " (booking #" << id << ")\n"
             << "    Check-in : " << stamp(checkInDay) << "\n"
             << "    Check-out: " << stamp(checkOutDay) << "  (" << nights
             << " night" << (nights == 1 ? "" : "s") << ")\n"
             << "    Charge   : " << money(gross) << "\n";
        if (discount > 0)
            cout << "    Discount : -" << money(discount)
                 << " (10% for " << LONG_STAY_NIGHTS << "+ nights)\n";
    }
    return chosen;
}

// Add nights after the current check-out. The extra days must be free in the
// room's interval tree and inside the one-year window.
bool HotelManager::extendStay(Guest* g, int bookingID, int extraNights, bool verbose) {
    StayNode* s = g->findStay(bookingID);
    if (!s) {
        if (verbose) cout << "  " << g->getName() << " has no booking #"
                          << bookingID << ".\n";
        return false;
    }
    if (s->status != "Booked") {
        if (verbose) cout << "  Booking #" << bookingID << " is " << s->status
                          << ". Only Booked stays can be extended.\n";
        return false;
    }
    int newOut = s->checkOut + extraNights;
    if (extraNights < 1 || newOut > windowEnd()) {
        if (verbose) cout << "  The stay must end on or before "
                          << dateString(windowEnd()) << ". Extension rejected.\n";
        return false;
    }
    RoomNode* room = rooms.findRoom(s->roomNumber);
    if (!room) return false;

    // Only the new days [oldCheckOut, newCheckOut) are tested
    IntervalNode* hit = room->stays.findOverlap(s->checkOut, newOut);
    if (hit) {
        if (verbose)
            cout << "  Room " << s->roomNumber << " is booked from "
                 << stamp(hit->checkIn) << " (booking #" << hit->bookingID
                 << "). Extension rejected, the stay is unchanged.\n";
        return false;
    }

    int oldOut = s->checkOut;
    room->stays.remove(s->checkIn);
    room->stays.insert(s->checkIn, newOut, bookingID);
    s->checkOut = newOut;

    double extra = extraNights * room->ratePerNight;
    s->gross += extra;
    g->addCharge("Extension: " + to_string(extraNights) + " extra night(s) x " +
                 money(room->ratePerNight) + " (booking #" +
                 to_string(bookingID) + ")", extra, oldOut);

    // The 10% discount applies to the whole room money once the stay is 7+ nights
    int totalNights = newOut - s->checkIn;
    double newDiscount = (totalNights >= LONG_STAY_NIGHTS)
                             ? s->gross * LONG_STAY_DISCOUNT : 0;
    double change = newDiscount - s->discount;
    if (change > 0.005)
        g->addCharge("Long-stay discount adjustment (booking #" +
                     to_string(bookingID) + ")", -change, oldOut);
    s->discount = newDiscount;

    if (verbose)
        cout << "  Extended booking #" << bookingID << " by " << extraNights
             << " night(s). New check-out: " << stamp(newOut) << "\n"
             << "    Extra charge: " << money(extra) << "\n"
             << "    New bill total: " << money(g->getTotalBill()) << "\n";
    return true;
}

// Free the room's dates, mark the stay Cancelled and credit the room money
// paid (after discount). Service charges are not refunded.
bool HotelManager::cancelStay(Guest* g, int bookingID, bool verbose) {
    StayNode* s = g->findStay(bookingID);
    if (!s) {
        if (verbose) cout << "  " << g->getName() << " has no booking #"
                          << bookingID << ".\n";
        return false;
    }
    if (s->status != "Booked") {
        if (verbose) cout << "  Booking #" << bookingID << " is " << s->status
                          << ". Only Booked stays can be cancelled.\n";
        return false;
    }
    RoomNode* room = rooms.findRoom(s->roomNumber);
    if (room) room->stays.remove(s->checkIn);
    s->status = "Cancelled";
    double credit = s->gross - s->discount;
    g->addCharge("Cancellation credit (booking #" + to_string(bookingID) + ")",
                 -credit, today());
    if (verbose)
        cout << "  Booking #" << bookingID << " cancelled. Room "
             << s->roomNumber << " is free again for "
             << dateString(s->checkIn) << " -> " << dateString(s->checkOut)
             << ".\n    Credit: " << money(credit) << "\n"
             << "    New bill total: " << money(g->getTotalBill()) << "\n";
    return true;
}

// Allowed on or after the check-in date. The booked nights are still paid
// and the room stays blocked until the booked check-out date.
bool HotelManager::checkOutStay(Guest* g, int bookingID, bool verbose) {
    StayNode* s = g->findStay(bookingID);
    if (!s) {
        if (verbose) cout << "  " << g->getName() << " has no booking #"
                          << bookingID << ".\n";
        return false;
    }
    if (s->status != "Booked") {
        if (verbose) cout << "  Booking #" << bookingID << " is " << s->status
                          << ". Only Booked stays can be checked out.\n";
        return false;
    }
    if (today() < s->checkIn) {
        if (verbose) cout << "  Booking #" << bookingID << " starts on "
                          << stamp(s->checkIn)
                          << ". Check-out is possible from that day.\n";
        return false;
    }
    s->status = "Completed";
    housekeeping.addRequest(s->roomNumber, REQUEST_TYPES[0], today());
    if (verbose)
        cout << "  Checked out booking #" << bookingID << " (room "
             << s->roomNumber << ").\n"
             << "  A cleaning request for room " << s->roomNumber
             << " was added to the housekeeping queue.\n\n"
             << g->billStatement();
    return true;
}

// A guest can be deleted only when no stay is still Booked. The room dates of
// finished stays are released, the hash node is unlinked first, and then the
// AVL tree deletes the guest.
bool HotelManager::deleteGuest(Guest* g, bool verbose) {
    if (g->hasBookedStay()) {
        if (verbose)
            cout << "  " << g->getName() << " still has a Booked stay. "
                 << "Cancel or check out first.\n";
        return false;
    }
    for (StayNode* s = g->getStays(); s; s = s->next) {
        if (s->status != "Completed") continue;       // Cancelled already freed
        RoomNode* room = rooms.findRoom(s->roomNumber);
        if (room) room->stays.remove(s->checkIn);
    }
    string name = g->getName();
    int id = g->getID();
    cnicIndex.remove(g->getCnic());        // 1) hash node first
    guests.remove(id);                     // 2) AVL tree deletes the guest
    if (verbose) cout << "  Deleted guest " << name << " (ID " << id << ").\n";
    return true;
}
