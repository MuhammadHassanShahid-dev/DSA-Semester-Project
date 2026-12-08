// Menus.cpp - main menu, six submenus and the screens behind them
#include "HotelManager.h"

// Asks for a CNIC and returns the guest (nullptr if cancelled or not found)
Guest* HotelManager::askGuest() {
    string cnic;
    if (!askCnic("Guest CNIC (Enter to cancel): ", cnic)) return nullptr;
    Guest* g = cnicIndex.find(cnic);
    if (!g) cout << "  No guest found with that CNIC.\n";
    return g;
}

// ===================== 1. Rooms and Availability =====================
void HotelManager::showRoomSummary() {
    int from = today(), to = windowEnd();
    int total = rooms.getCount(), booked = rooms.bookedRoomCount();
    cout << "\n===== ROOM SUMMARY =====\n"
         << "Window: " << dateString(from) << " -> " << dateString(to)
         << " (all times " << CHECK_TIME << ")\n"
         << "Total rooms: " << total << " | Rooms with bookings: " << booked
         << " | Rooms with no bookings: " << total - booked << "\n\n"
         << rooms.summaryText();
    string raw = trim(readLine("\nRoom number for booked and free dates "
                               "(Enter to skip): "));
    if (raw.empty()) return;
    int num;
    RoomNode* room = parseInt(raw, num) ? rooms.findRoom(num) : nullptr;
    if (!room) { cout << "  That room does not exist.\n"; return; }
    cout << rooms.roomDetailText(room, from, to);
}

void HotelManager::menuFreeRooms() const {
    int checkIn, nights;
    if (!askStay(checkIn, nights)) return;
    int checkOut = checkIn + nights;
    cout << "\n--- Availability: " << stamp(checkIn) << "  ->  "
         << stamp(checkOut) << " ---\n"
         << rooms.availabilityText(checkIn, checkOut)
         << "A booking takes the lowest-numbered FREE room of its type.\n";
}

void HotelManager::menuCheckRoom() const {
    int num = readInt("Room number: ", 1, 999999);
    RoomNode* room = rooms.findRoom(num);
    if (!room) { cout << "  Room " << num << " does not exist.\n"; return; }
    int checkIn, nights;
    if (!askStay(checkIn, nights)) return;
    int checkOut = checkIn + nights;
    cout << "  Checking " << stamp(checkIn) << "  ->  " << stamp(checkOut) << "\n";
    IntervalNode* hit = room->stays.findOverlap(checkIn, checkOut);
    if (!hit) cout << "  Room " << num << " is FREE for this stay.\n";
    else cout << "  Room " << num << " is NOT free. It clashes with booking #"
              << hit->bookingID << " (" << stamp(hit->checkIn) << "  ->  "
              << stamp(hit->checkOut) << ").\n";
}

void HotelManager::roomsMenu() {
    while (true) {
        cout << "\n--- ROOMS AND AVAILABILITY ---\n"
             << " 1. Room summary (booked and free dates)\n"
             << " 2. Show free rooms for a date range\n"
             << " 3. Check if one room is free (interval tree)\n"
             << " r. Return to main menu\n";
        int c = readMenuChoice("Choose: ", 3);
        if (c == -1) return;
        if (c == 1) showRoomSummary();
        else if (c == 2) menuFreeRooms();
        else menuCheckRoom();
    }
}

// ============================ 2. Guests ============================
void HotelManager::menuRegister() {
    string name = readName("Guest name: ");
    string cnic, phone;
    if (!askCnic("CNIC (13 digits, dashes allowed, Enter to cancel): ", cnic))
        return;
    if (cnicIndex.find(cnic)) {
        cout << "  A guest with this CNIC already exists.\n";
        return;
    }
    if (!askPhone("Phone (11 digits, e.g. 0300-1234567, Enter to cancel): ", phone))
        return;
    Guest* g = registerGuest(name, cnic, phone);
    if (!g) cout << "  A guest with this CNIC already exists.\n";
    else cout << "  Registered: " << g->info() << "\n";
}

void HotelManager::menuFindByCnic() {
    string cnic;
    if (!askCnic("CNIC to search (Enter to cancel): ", cnic)) return;
    Guest* g = cnicIndex.find(cnic);
    if (!g) { cout << "  No guest found with that CNIC.\n"; return; }
    cout << "  " << g->info() << "\n" << g->staysText();
}

void HotelManager::menuFindByID() const {
    int id = readInt("Guest ID to search: ", 1, 999999999);
    Guest* g = guests.search(id);
    if (!g) { cout << "  No guest with ID " << id << ".\n"; return; }
    cout << "  " << g->info() << "\n" << g->staysText();
}

void HotelManager::showGuests() const {
    cout << "\n--- Guests sorted by ID (AVL inorder) ---\n";
    int total = guests.getCount();
    if (total == 0) { cout << "  (no guests yet)\n"; return; }
    int limit = 0;                         // 0 = show all
    if (total > 50 && !readYesNo("  There are " + to_string(total) +
                                 " guests. Show all? (n = first 50): "))
        limit = 50;
    cout << guests.inorder(limit);
    if (limit > 0) cout << "  ... " << total - limit << " more guests not shown\n";
    cout << "Guests: " << total << " | AVL height: " << guests.getHeight() << "\n";
}

void HotelManager::showGuestTree() const {
    cout << "\n--- Guest tree, level by level (queue) ---\n"
         << guests.levelOrder(5)
         << "Guests: " << guests.getCount() << " | AVL height: "
         << guests.getHeight() << "\n";
}

void HotelManager::showHashStats() const {
    cout << "\n--- CNIC hash table ---\n"
         << "  Table size    : " << cnicIndex.getTableSize() << "\n"
         << "  Guests stored : " << cnicIndex.getCount() << "\n"
         << "  Load factor   : "
         << fixedNum((double)cnicIndex.getCount() / cnicIndex.getTableSize(), 2)
         << " (rehash above 0.75)\n"
         << "  Longest chain : " << cnicIndex.longestChain() << "\n"
         << "  Rehashes done : " << cnicIndex.getRehashes() << "\n";
}

void HotelManager::menuDeleteGuest() {
    Guest* g = askGuest();
    if (!g) return;
    cout << "  " << g->info() << "\n";
    if (g->hasBookedStay()) {
        cout << "  " << g->getName() << " still has a Booked stay. "
             << "Cancel or check out first.\n";
        return;
    }
    if (!readYesNo("  Delete this guest and the bill? (y/n): ")) {
        cout << "  Cancelled.\n";
        return;
    }
    deleteGuest(g, true);
}

void HotelManager::guestsMenu() {
    while (true) {
        cout << "\n--- GUESTS ---\n"
             << " 1. Register guest\n"
             << " 2. Find guest by CNIC (hash table)\n"
             << " 3. Find guest by ID (AVL tree)\n"
             << " 4. Show all guests sorted by ID\n"
             << " 5. Show guest tree level by level (queue)\n"
             << " 6. Hash table statistics\n"
             << " 7. Delete guest\n"
             << " r. Return to main menu\n";
        int c = readMenuChoice("Choose: ", 7);
        if (c == -1) return;
        switch (c) {
            case 1: menuRegister(); break;
            case 2: menuFindByCnic(); break;
            case 3: menuFindByID(); break;
            case 4: showGuests(); break;
            case 5: showGuestTree(); break;
            case 6: showHashStats(); break;
            case 7: menuDeleteGuest(); break;
        }
    }
}

// ============================= 3. Stays =============================
void HotelManager::menuBook() {
    string cnic;
    if (!askCnic("Guest CNIC (Enter to cancel): ", cnic)) return;
    Guest* g = cnicIndex.find(cnic);
    if (g) {
        cout << "  Found guest: " << g->getName() << "\n";
    } else {                               // new guest: register first
        cout << "  New guest - please enter details.\n";
        string name = readName("Guest name: ");
        string phone;
        if (!askPhone("Phone (11 digits, e.g. 0300-1234567, Enter to cancel): ", phone))
            return;
        g = registerGuest(name, cnic, phone);
        cout << "  Registered: " << g->info() << "\n";
    }

    cout << "  Room types:\n";
    for (int i = 0; i < NUM_TYPES; i++)
        cout << "    " << i + 1 << ". " << pad(TYPE_NAMES[i], 15)
             << money(TYPE_RATES[i]) << " per night\n";
    int t = readInt("Choose room type (1-" + to_string(NUM_TYPES) + "): ",
                    1, NUM_TYPES) - 1;

    int checkIn, nights;
    if (!askStay(checkIn, nights)) return;
    cout << "  Check-out will be: " << stamp(checkIn + nights) << "\n";
    bookRoom(g, t, checkIn, nights, true);
}

void HotelManager::menuExtend() {
    Guest* g = askGuest();
    if (!g) return;
    if (!g->hasBookedStay()) {
        cout << "  " << g->getName() << " has no Booked stay to extend.\n";
        return;
    }
    cout << "  Stays of " << g->getName() << ":\n" << g->staysText();
    int id = readInt("Booking ID to extend: ", 1, 999999999);
    int extra = readInt("Extra nights (1-" + to_string(WINDOW_DAYS) + "): ",
                        1, WINDOW_DAYS);
    extendStay(g, id, extra, true);
}

void HotelManager::menuCancel() {
    Guest* g = askGuest();
    if (!g) return;
    if (!g->hasBookedStay()) {
        cout << "  " << g->getName() << " has no Booked stay to cancel.\n";
        return;
    }
    cout << "  Stays of " << g->getName() << ":\n" << g->staysText();
    int id = readInt("Booking ID to cancel: ", 1, 999999999);
    StayNode* s = g->findStay(id);
    if (!s || s->status != "Booked") {     // let cancelStay print the reason
        cancelStay(g, id, true);
        return;
    }
    if (!readYesNo("  Cancel booking #" + to_string(id) + "? (y/n): ")) {
        cout << "  Cancelled.\n";
        return;
    }
    cancelStay(g, id, true);
}

void HotelManager::menuCheckOut() {
    Guest* g = askGuest();
    if (!g) return;
    if (!g->hasBookedStay()) {
        cout << "  " << g->getName() << " has no Booked stay to check out.\n";
        return;
    }
    cout << "  Stays of " << g->getName() << ":\n" << g->staysText();
    int id = readInt("Booking ID to check out: ", 1, 999999999);
    checkOutStay(g, id, true);
}

void HotelManager::staysMenu() {
    while (true) {
        cout << "\n--- STAYS ---\n"
             << " 1. Book a room (min-heap picks the lowest free room)\n"
             << " 2. Extend a stay\n"
             << " 3. Cancel a stay\n"
             << " 4. Check out\n"
             << " r. Return to main menu\n";
        int c = readMenuChoice("Choose: ", 4);
        if (c == -1) return;
        if (c == 1) menuBook();
        else if (c == 2) menuExtend();
        else if (c == 3) menuCancel();
        else menuCheckOut();
    }
}

// ============================ 4. Billing ============================
// Preset services only; the date must fall inside one of the Booked stays
void HotelManager::menuAddCharge() {
    Guest* g = askGuest();
    if (!g) return;
    if (!g->hasBookedStay()) {
        cout << "  " << g->getName() << " has no Booked stay, so a service "
             << "cannot be added.\n";
        return;
    }
    cout << "  Stays of " << g->getName() << ":\n" << g->staysText()
         << "  Services:\n";
    for (int i = 0; i < NUM_SERVICES; i++)
        cout << "    " << i + 1 << ". " << pad(SERVICE_NAMES[i], 15)
             << money(SERVICE_PRICES[i]) << "\n";
    int s = readInt("Choose service (1-" + to_string(NUM_SERVICES) + "): ",
                    1, NUM_SERVICES) - 1;
    int qty = readInt("Quantity (1-20): ", 1, 20);

    int date;
    while (true) {
        if (!askDate("Service date (DD-MM-YYYY, Enter to cancel): ", date))
            return;
        if (g->hasStayOn(date)) break;
        cout << "  The date must fall within one of the Booked stays above.\n";
    }

    double amount = qty * SERVICE_PRICES[s];
    g->addCharge(SERVICE_NAMES[s] + " x" + to_string(qty) + " (" +
                 money(SERVICE_PRICES[s]) + " each)", amount, date);
    cout << "  Added: " << dateString(date) << " | " << SERVICE_NAMES[s]
         << " x" << qty << " | " << money(amount) << "\n"
         << "  New bill total: " << money(g->getTotalBill()) << "\n";
}

void HotelManager::menuPrintBill() {
    Guest* g = askGuest();
    if (!g) return;
    if (!g->hasStays()) {
        cout << "  " << g->getName() << " has no booking, so there is no bill.\n";
        return;
    }
    cout << "\n" << g->billStatement();
}

void HotelManager::billingMenu() {
    while (true) {
        cout << "\n--- BILLING ---\n"
             << " 1. Add service charge\n"
             << " 2. Print guest bill\n"
             << " r. Return to main menu\n";
        int c = readMenuChoice("Choose: ", 2);
        if (c == -1) return;
        if (c == 1) menuAddCharge();
        else menuPrintBill();
    }
}

// ========================== 5. Housekeeping ==========================
void HotelManager::menuAddRequest() {
    int num = readInt("Room number: ", 1, 999999);
    if (!rooms.findRoom(num)) {
        cout << "  Room " << num << " does not exist.\n";
        return;
    }
    cout << "  Request types:\n";
    for (int i = 0; i < NUM_REQUEST_TYPES; i++)
        cout << "    " << i + 1 << ". " << REQUEST_TYPES[i] << "\n";
    int t = readInt("Choose request type (1-" + to_string(NUM_REQUEST_TYPES) +
                    "): ", 1, NUM_REQUEST_TYPES) - 1;
    housekeeping.addRequest(num, REQUEST_TYPES[t], today());
    cout << "  Added: room " << num << " | " << REQUEST_TYPES[t]
         << ". Requests waiting: " << housekeeping.getCount() << "\n";
}

void HotelManager::menuServeNext() {
    HousekeepingRequest r;
    if (!housekeeping.serveNext(r)) {
        cout << "  No housekeeping requests are waiting.\n";
        return;
    }
    cout << "  Served: room " << r.roomNumber << " | " << r.requestType
         << " (requested " << dateString(r.day) << "). Requests waiting: "
         << housekeeping.getCount() << "\n";
}

void HotelManager::housekeepingMenu() {
    while (true) {
        cout << "\n--- HOUSEKEEPING ---\n"
             << " 1. Add request\n"
             << " 2. Serve next request (first come, first served)\n"
             << " 3. Show queue\n"
             << " r. Return to main menu\n";
        int c = readMenuChoice("Choose: ", 3);
        if (c == -1) return;
        if (c == 1) menuAddRequest();
        else if (c == 2) menuServeNext();
        else cout << "\n--- Housekeeping queue (front first) ---\n"
                  << housekeeping.text();
    }
}

// ================= 6. Data, Files and Analysis =================
void HotelManager::menuSave() {
    string path = trim(readLine("File name (Enter for " + DEFAULT_FILE + "): "));
    if (path.empty()) path = DEFAULT_FILE;
    saveToFile(path, true);
}

void HotelManager::menuLoad() {
    string path = trim(readLine("File name (Enter for " + DEFAULT_FILE + "): "));
    if (path.empty()) path = DEFAULT_FILE;
    if (!readYesNo("  Loading replaces all current data. Continue? (y/n): ")) {
        cout << "  Cancelled.\n";
        return;
    }
    loadFromFile(path);
}

void HotelManager::dataMenu() {
    while (true) {
        cout << "\n--- DATA, FILES AND ANALYSIS ---\n"
             << " 1. Save to file\n"
             << " 2. Load from file\n"
             << " 3. Load sample data (3 guests, 8 bookings)\n"
             << " 4. Generate " << GENERATED_GUESTS << " guests\n"
             << " 5. Run benchmark\n"
             << " r. Return to main menu\n";
        int c = readMenuChoice("Choose: ", 5);
        if (c == -1) return;
        switch (c) {
            case 1: menuSave(); break;
            case 2: menuLoad(); break;
            case 3: loadSampleData(); break;
            case 4:
                if (readYesNo("  This adds " + to_string(GENERATED_GUESTS) +
                              " guests with bookings. Continue? (y/n): "))
                    generateData(GENERATED_GUESTS, true);
                else cout << "  Cancelled.\n";
                break;
            case 5: runBenchmark(); break;
        }
    }
}

// ============================ main menu ============================
void HotelManager::run() {
    while (true) {
        cout << "\n===== HOTEL MANAGEMENT =====\n"
             << "Today: " << dateString(today()) << " | Bookings open until "
             << dateString(windowEnd()) << "\n"
             << " 1. Rooms and Availability\n"
             << " 2. Guests\n"
             << " 3. Stays\n"
             << " 4. Billing\n"
             << " 5. Housekeeping\n"
             << " 6. Data, Files and Analysis\n"
             << " 0. Exit\n";
        int choice = readInt("Choose: ", 0, 6);
        switch (choice) {
            case 1: roomsMenu(); break;
            case 2: guestsMenu(); break;
            case 3: staysMenu(); break;
            case 4: billingMenu(); break;
            case 5: housekeepingMenu(); break;
            case 6: dataMenu(); break;
            case 0:
                if (readYesNo("Save before exit? (y/n): ")) {
                    string path = trim(readLine("File name (Enter for " +
                                                DEFAULT_FILE + "): "));
                    saveToFile(path.empty() ? DEFAULT_FILE : path, true);
                }
                cout << "Goodbye.\n";
                return;
        }
    }
}
