// HotelManager.h - the main controller. It owns every data structure and is
// the only class that talks to the user. Its functions are spread over:
//   HotelManager.cpp : rooms, register, book, extend, cancel, check-out, delete
//   Menus.cpp        : main menu, the six submenus and their screens
//   FileIO.cpp       : save to / load from file
//   DataGen.cpp      : sample data and the 1,500-guest generator
//   Benchmark.cpp    : hash vs linear, interval tree vs linear, AVL vs BST
#ifndef HOTELMANAGER_H
#define HOTELMANAGER_H

#include "Utils.h"
#include "IntervalTree.h"
#include "RoomHeap.h"
#include "RoomList.h"
#include "Queue.h"
#include "HousekeepingQueue.h"
#include "Guest.h"
#include "GuestAVL.h"
#include "CnicHashTable.h"
#include "PlainBST.h"

const int GENERATED_GUESTS = 1500;         // size of the generated dataset

class HotelManager {
private:
    // Declaration order matters: members are destroyed in reverse order, so
    // the hash table (which only points at guests) goes before the AVL tree.
    GuestAVL guests;
    CnicHashTable cnicIndex;
    RoomList rooms;
    RoomHeap heaps[NUM_TYPES];             // one min-heap per room type
    HousekeepingQueue housekeeping;
    int nextGuestID, nextBookingID;

    // ---------- core operations (HotelManager.cpp) ----------
    static void populateRooms(RoomList& list);       // the 35 rooms (no heaps)
    Guest* registerGuest(const string& name, const string& cnic,
                         const string& phone);
    int bookRoom(Guest* g, int typeIdx, int checkInDay, int nights, bool verbose);
    bool extendStay(Guest* g, int bookingID, int extraNights, bool verbose);
    bool cancelStay(Guest* g, int bookingID, bool verbose);
    bool checkOutStay(Guest* g, int bookingID, bool verbose);
    bool deleteGuest(Guest* g, bool verbose);

    // ---------- file handling (FileIO.cpp) ----------
    bool parseFile(const string& path, GuestAVL& g, CnicHashTable& idx,
                   RoomList& r, HousekeepingQueue& hk, int& nextG, int& nextB,
                   string& error) const;

    // ---------- menus (Menus.cpp) ----------
    Guest* askGuest();                     // asks a CNIC, finds the guest
    void roomsMenu();
    void guestsMenu();
    void staysMenu();
    void billingMenu();
    void housekeepingMenu();
    void dataMenu();
    void showRoomSummary();
    void menuFreeRooms() const;
    void menuCheckRoom() const;
    void menuRegister();
    void menuFindByCnic();
    void menuFindByID() const;
    void showGuests() const;
    void showGuestTree() const;
    void showHashStats() const;
    void menuDeleteGuest();
    void menuBook();
    void menuExtend();
    void menuCancel();
    void menuCheckOut();
    void menuAddCharge();
    void menuPrintBill();
    void menuAddRequest();
    void menuServeNext();
    void menuSave();
    void menuLoad();

public:
    HotelManager();
    void run();                                      // main menu (Menus.cpp)

    bool saveToFile(const string& path, bool verbose);   // FileIO.cpp
    bool loadFromFile(const string& path);               // FileIO.cpp
    void loadSampleData();                               // DataGen.cpp
    void generateData(int count, bool verbose);          // DataGen.cpp
    void runBenchmark();                                 // Benchmark.cpp
};

#endif
