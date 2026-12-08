// DataGen.cpp - sample data (8 booking cases) and the dataset generator
#include <cstdlib>
#include "HotelManager.h"

// 3 guests and 8 bookings (dates relative to today) showing the key cases
void HotelManager::loadSampleData() {
    if (cnicIndex.find("3520112345671") || cnicIndex.find("6110198765432") ||
        cnicIndex.find("1730155512349")) {
        cout << "  A sample CNIC is already registered, so nothing was loaded.\n";
        return;
    }
    cout << "  This creates 3 sample guests and runs 8 booking requests,\n"
         << "  so some rooms will become booked.\n";
    if (!readYesNo("  Continue? (y/n): ")) { cout << "  Cancelled.\n"; return; }

    Guest* ali = registerGuest("Ali Khan", "3520112345671", "03001234567");
    Guest* sara = registerGuest("Sara Ahmed", "6110198765432", "03111234567");
    Guest* bilal = registerGuest("Bilal Raza", "1730155512349", "03211234567");
    int d = today();

    cout << "\n  Loaded 3 guests. Running 8 booking requests:\n";
    cout << "\n 1) Ali, Basic, tomorrow, 4 nights (lowest free room)\n";
    bookRoom(ali, 0, d + 1, 4, true);
    cout << "\n 2) Sara, Basic, in 3 days, 4 nights (101 busy, so next room)\n";
    bookRoom(sara, 0, d + 3, 4, true);
    cout << "\n 3) Bilal, Basic, in 5 days, 3 nights (back-to-back: 101 is free again)\n";
    bookRoom(bilal, 0, d + 5, 3, true);
    cout << "\n 4) Ali, Business Class, in 10 days, 5 nights\n";
    bookRoom(ali, 1, d + 10, 5, true);
    cout << "\n 5) Sara, Premium Class, tomorrow, 7 nights (10% long-stay discount)\n";
    bookRoom(sara, 2, d + 1, 7, true);
    cout << "\n 6) Ali, Premium Suite, in 20 days, 3 nights (room 401)\n";
    bookRoom(ali, 3, d + 20, 3, true);
    cout << "\n 7) Sara, Premium Suite, in 21 days, 2 nights (401 busy, so room 402)\n";
    bookRoom(sara, 3, d + 21, 2, true);
    cout << "\n 8) Bilal, Premium Suite, in 22 days, 1 night (both suites busy)\n";
    bookRoom(bilal, 3, d + 22, 1, true);
}

// ---------- generator ----------
static const int NUM_NAMES = 20;
static const string FIRST_NAMES[NUM_NAMES] = {
    "Ali", "Ahmed", "Hassan", "Usman", "Bilal", "Hamza", "Zain", "Omar",
    "Fahad", "Imran", "Sara", "Ayesha", "Fatima", "Hira", "Maryam", "Zainab",
    "Noor", "Iqra", "Sana", "Amna"};
static const string LAST_NAMES[NUM_NAMES] = {
    "Khan", "Ahmed", "Malik", "Butt", "Raza", "Shah", "Qureshi", "Siddiqui",
    "Chaudhry", "Sheikh", "Mirza", "Abbasi", "Baig", "Rana", "Javed", "Hussain",
    "Iqbal", "Farooqi", "Niazi", "Awan"};

static string randomDigits(int n) {
    string s;
    for (int i = 0; i < n; i++) s += (char)('0' + rand() % 10);
    return s;
}

// Room type with weights: Basic 40%, Business 30%, Premium Class 22%, Suite 8%
static int randomType() {
    int r = rand() % 100;
    if (r < 40) return 0;
    if (r < 70) return 1;
    if (r < 92) return 2;
    return 3;
}

// Creates 'count' guests with one or two booking attempts each, plus some
// extensions, cancellations, service charges, check-outs and housekeeping
// requests. The seed is fixed, so the dataset is always the same.
void HotelManager::generateData(int count, bool verbose) {
    srand(20261021);
    int created = 0, accepted = 0, rejected = 0, extended = 0, cancelled = 0;
    int serviceLines = 0, checkedOut = 0;
    int base = today();

    for (int i = 0; i < count; i++) {
        string name = FIRST_NAMES[rand() % NUM_NAMES] + " " + LAST_NAMES[rand() % NUM_NAMES];
        string cnic;
        do { cnic = randomDigits(13); } while (cnicIndex.find(cnic));
        string phone = "03" + randomDigits(9);
        Guest* g = registerGuest(name, cnic, phone);
        if (!g) continue;
        created++;

        int attempts = (rand() % 5 == 0) ? 2 : 1;
        for (int a = 0; a < attempts; a++) {
            int offset = (rand() % 12 == 0) ? 0 : rand() % 300;
            int nights = 1 + rand() % 10;
            int room = bookRoom(g, randomType(), base + offset, nights, false);
            if (room < 0) { rejected++; continue; }
            accepted++;
            int bookingID = nextBookingID - 1;

            int r = rand() % 100;
            if (r < 8) {                                   // cancel
                if (cancelStay(g, bookingID, false)) cancelled++;
                continue;
            }
            if (r < 16 && extendStay(g, bookingID, 1 + rand() % 3, false))
                extended++;

            if (rand() % 100 < 25) {                       // a service charge
                StayNode* s = g->findStay(bookingID);
                int s2 = rand() % NUM_SERVICES;
                int day = s->checkIn + rand() % (s->checkOut - s->checkIn);
                g->addCharge(SERVICE_NAMES[s2] + " x1 (" +
                             money(SERVICE_PRICES[s2]) + " each)",
                             SERVICE_PRICES[s2], day);
                serviceLines++;
            }
            StayNode* st = g->findStay(bookingID);
            if (st->checkIn == base && rand() % 2 == 0 &&
                checkOutStay(g, bookingID, false))
                checkedOut++;
        }
    }
    for (int i = 0; i < 20; i++) {                         // some housekeeping
        int t = rand() % NUM_TYPES;
        int room = FIRST_ROOM[t] + rand() % ROOMS_PER_TYPE[t];
        housekeeping.addRequest(room, REQUEST_TYPES[rand() % NUM_REQUEST_TYPES], base);
    }

    if (verbose) {
        cout << "  Generated " << created << " guests.\n"
             << "  Bookings accepted: " << accepted
             << " | rejected (no free room): " << rejected << "\n"
             << "  Extensions: " << extended << " | cancellations: " << cancelled
             << " | check-outs: " << checkedOut << " | service lines: "
             << serviceLines << "\n"
             << "  Hash table: " << cnicIndex.getCount() << " CNICs, size "
             << cnicIndex.getTableSize() << ", rehashes "
             << cnicIndex.getRehashes() << "\n"
             << "  AVL tree: " << guests.getCount() << " guests, height "
             << guests.getHeight() << "\n"
             << "  Housekeeping queue: " << housekeeping.getCount()
             << " request(s)\n";
    }
}
