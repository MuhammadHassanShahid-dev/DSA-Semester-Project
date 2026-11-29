// Guest.cpp
#include "Guest.h"

Guest::Guest(int id, const string& n, const string& c, const string& p)
    : guestID(id), name(n), cnic(c), phone(p),
      stays(nullptr), stayTail(nullptr), billHead(nullptr), billTail(nullptr) {}

Guest::~Guest() {
    while (stays) {
        StayNode* t = stays;
        stays = stays->next;
        delete t;
    }
    while (billHead) {
        ChargeNode* t = billHead;
        billHead = billHead->next;
        delete t;
    }
}

int Guest::getID() const { return guestID; }
const string& Guest::getName() const { return name; }
const string& Guest::getCnic() const { return cnic; }
const string& Guest::getPhone() const { return phone; }
StayNode* Guest::getStays() const { return stays; }
bool Guest::hasStays() const { return stays != nullptr; }

bool Guest::hasBookedStay() const {
    for (StayNode* s = stays; s; s = s->next)
        if (s->status == "Booked") return true;
    return false;
}

// A service may be charged from the check-in day up to the check-out day
// (the guest is still in the room until 12:00 PM on the check-out day).
bool Guest::hasStayOn(int day) const {
    for (StayNode* s = stays; s; s = s->next)
        if (s->status == "Booked" && day >= s->checkIn && day <= s->checkOut)
            return true;
    return false;
}

StayNode* Guest::findStay(int bookingID) const {
    for (StayNode* s = stays; s; s = s->next)
        if (s->bookingID == bookingID) return s;
    return nullptr;
}

StayNode* Guest::addStay(int bookingID, int room, int in, int out,
                         double gross, double discount) {
    StayNode* node = new StayNode(bookingID, room, in, out, gross, discount);
    if (!stays) stays = stayTail = node;
    else { stayTail->next = node; stayTail = node; }
    return node;
}

void Guest::addCharge(const string& description, double amount, int day) {
    ChargeNode* node = new ChargeNode(description, amount, day);
    if (!billHead) billHead = billTail = node;
    else { billTail->next = node; billTail = node; }
}

double Guest::getTotalBill() const {
    double total = 0;
    for (ChargeNode* c = billHead; c; c = c->next) total += c->amount;
    return total;
}

string Guest::info() const {
    return "ID " + to_string(guestID) + " | " + name + " | CNIC " + cnic +
           " | Phone " + phone;
}

string Guest::staysText() const {
    string text;
    for (StayNode* s = stays; s; s = s->next)
        text += "  Booking #" + to_string(s->bookingID) + ": Room " +
                to_string(s->roomNumber) + ", " + stamp(s->checkIn) +
                "  ->  " + stamp(s->checkOut) + ", " + s->status + "\n";
    return text.empty() ? "  (no stays)\n" : text;
}

string Guest::billStatement() const {
    string text = "Bill for " + name + " (Guest ID " +
                  to_string(guestID) + ")\n";
    for (ChargeNode* c = billHead; c; c = c->next)
        text += "  " + dateString(c->day) + " | " + c->description +
                " | " + money(c->amount) + "\n";
    return text + "  TOTAL: " + money(getTotalBill()) + "\n";
}

void Guest::saveTo(ofstream& out) const {
    out << "G " << guestID << "|" << name << "|" << cnic << "|" << phone << "\n";
    for (StayNode* s = stays; s; s = s->next)
        out << "S " << s->bookingID << "|" << s->roomNumber << "|"
            << s->checkIn << "|" << s->checkOut << "|" << s->status << "|"
            << money(s->gross) << "|" << money(s->discount) << "\n";
    for (ChargeNode* c = billHead; c; c = c->next)
        out << "C " << c->day << "|" << money(c->amount) << "|"
            << c->description << "\n";
}
