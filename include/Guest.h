// Guest.h - a guest owns a linked list of stays and a linked list of bill
// lines (charges). The AVL tree owns the Guest objects themselves.
#ifndef GUEST_H
#define GUEST_H

#include <fstream>
#include "Utils.h"

class ChargeNode {
public:
    string description;
    double amount;                         // negative = discount or credit
    int day;                               // day number of the charge
    ChargeNode* next;
    ChargeNode(const string& d, double a, int dy)
        : description(d), amount(a), day(dy), next(nullptr) {}
};

class StayNode {
public:
    int bookingID, roomNumber, checkIn, checkOut;
    string status;                         // Booked, Cancelled, Completed
    double gross, discount;                // room money before / discount
    StayNode* next;
    StayNode(int id, int room, int in, int out, double g, double d)
        : bookingID(id), roomNumber(room), checkIn(in), checkOut(out),
          status("Booked"), gross(g), discount(d), next(nullptr) {}
};

class Guest {
private:
    int guestID;
    string name, cnic, phone;
    StayNode *stays, *stayTail;
    ChargeNode *billHead, *billTail;

public:
    Guest(int id, const string& n, const string& c, const string& p);
    ~Guest();
    Guest(const Guest&) = delete;
    Guest& operator=(const Guest&) = delete;

    int getID() const;
    const string& getName() const;
    const string& getCnic() const;
    const string& getPhone() const;
    StayNode* getStays() const;            // first stay (for loops)
    bool hasStays() const;
    bool hasBookedStay() const;            // at least one stay with status Booked
    bool hasStayOn(int day) const;         // day inside a Booked stay
    StayNode* findStay(int bookingID) const;

    StayNode* addStay(int bookingID, int room, int in, int out,
                      double gross, double discount);      // O(1) at tail
    void addCharge(const string& description, double amount, int day);  // O(1)
    double getTotalBill() const;

    string info() const;
    string staysText() const;
    string billStatement() const;
    void saveTo(ofstream& out) const;      // G, S and C lines of the data file
};

#endif
