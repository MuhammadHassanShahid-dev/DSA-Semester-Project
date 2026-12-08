// FileIO.cpp - save to and load from hotel_data.txt
//
// File format (one record per line):
//   HOTEL_DATA_V1
//   NEXT <nextGuestID> <nextBookingID>
//   GUESTS <n>
//   G <id>|<name>|<cnic>|<phone>                  (then its stays and charges)
//   S <bookingID>|<room>|<checkIn>|<checkOut>|<status>|<gross>|<discount>
//   C <day>|<amount>|<description>
//   HK <n>
//   H <room>|<type>|<day>
//   END
#include <fstream>
#include "HotelManager.h"

// ---------- small helpers for reading lines ----------
static int countPipes(const string& s) {
    int n = 0;
    for (size_t i = 0; i < s.length(); i++)
        if (s[i] == '|') n++;
    return n;
}

// Next '|' separated field; pos moves past the separator
static string nextField(const string& s, size_t& pos) {
    size_t p = s.find('|', pos);
    string f = (p == string::npos) ? s.substr(pos) : s.substr(pos, p - pos);
    pos = (p == string::npos) ? s.length() : p + 1;
    return f;
}

static bool validStatus(const string& s) {
    return s == "Booked" || s == "Cancelled" || s == "Completed";
}

// Reads the next line (without a trailing '\r'); false at end of file
static bool nextLine(ifstream& in, string& line, int& lineNo) {
    if (!getline(in, line)) return false;
    lineNo++;
    if (!line.empty() && line[line.length() - 1] == '\r')
        line.erase(line.length() - 1);
    return true;
}

// Builds the error text and returns false, so callers can "return fail(...)"
static bool fail(string& error, int lineNo, const string& message) {
    error = "Line " + to_string(lineNo) + ": " + message;
    return false;
}

// ---------- save ----------
bool HotelManager::saveToFile(const string& path, bool verbose) {
    ofstream out(path.c_str());
    if (!out) {
        if (verbose) cout << "  Cannot create the file \"" << path << "\".\n";
        return false;
    }
    out << "HOTEL_DATA_V1\n"
        << "NEXT " << nextGuestID << " " << nextBookingID << "\n"
        << "GUESTS " << guests.getCount() << "\n";
    guests.saveTo(out);
    out << "HK " << housekeeping.getCount() << "\n";
    housekeeping.saveTo(out);
    out << "END\n";
    out.close();
    if (out.fail()) {
        if (verbose) cout << "  Writing to \"" << path << "\" failed.\n";
        return false;
    }
    if (verbose)
        cout << "  Saved " << guests.getCount() << " guests and "
             << housekeeping.getCount() << " housekeeping request(s) to \""
             << path << "\".\n";
    return true;
}

// ---------- parse (checks every line; fills the structures it is given) ----
bool HotelManager::parseFile(const string& path, GuestAVL& ga, CnicHashTable& idx,
                             RoomList& rl, HousekeepingQueue& hk, int& nextG,
                             int& nextB, string& error) const {
    ifstream in(path.c_str());
    if (!in) { error = "Cannot open the file \"" + path + "\"."; return false; }

    string line;
    int lineNo = 0;
    if (!nextLine(in, line, lineNo) || line != "HOTEL_DATA_V1")
        return fail(error, lineNo, "this is not a hotel data file");

    // NEXT <guestID> <bookingID>
    if (!nextLine(in, line, lineNo) || line.compare(0, 5, "NEXT ") != 0)
        return fail(error, lineNo, "expected the NEXT line");
    {
        string rest = line.substr(5);
        size_t sp = rest.find(' ');
        if (sp == string::npos || !parseInt(rest.substr(0, sp), nextG) ||
            !parseInt(rest.substr(sp + 1), nextB) || nextG < 1 || nextB < 1 ||
            nextG > 100000000 || nextB > 100000000)
            return fail(error, lineNo, "bad NEXT line");
    }

    // GUESTS <n>
    int guestTotal = 0;
    if (!nextLine(in, line, lineNo) || line.compare(0, 7, "GUESTS ") != 0 ||
        !parseInt(line.substr(7), guestTotal) || guestTotal < 0)
        return fail(error, lineNo, "expected the GUESTS line");

    // guest blocks until the HK line
    Guest* cur = nullptr;
    int guestsRead = 0;
    int hkTotal = -1;
    while (hkTotal < 0) {
        if (!nextLine(in, line, lineNo))
            return fail(error, lineNo, "file ends before the HK line");
        if (line.compare(0, 3, "HK ") == 0) {
            if (!parseInt(line.substr(3), hkTotal) || hkTotal < 0)
                return fail(error, lineNo, "bad HK line");
            break;
        }
        if (line.length() < 3 || line[1] != ' ') return fail(error, lineNo, "unknown line");
        string body = line.substr(2);
        size_t pos = 0;

        if (line[0] == 'G') {
            if (countPipes(body) != 3) return fail(error, lineNo, "a guest line needs 4 fields");
            int id;
            if (!parseInt(nextField(body, pos), id) || id < 1 || id >= nextG)
                return fail(error, lineNo, "bad guest ID");
            string name = nextField(body, pos);
            string cnic = nextField(body, pos);
            string phone = nextField(body, pos);
            string fixedCnic, fixedPhone, msg;
            if (name.empty() || (int)name.length() > MAX_NAME_LEN) return fail(error, lineNo, "bad guest name");
            if (!normalizeCnic(cnic, fixedCnic, msg) || fixedCnic != cnic)
                return fail(error, lineNo, "bad CNIC");
            if (!normalizePhone(phone, fixedPhone, msg) || fixedPhone != phone)
                return fail(error, lineNo, "bad phone number");
            Guest* g = new Guest(id, name, cnic, phone);
            if (!ga.insert(g)) { delete g; return fail(error, lineNo, "duplicate guest ID"); }
            if (!idx.insert(cnic, g)) { ga.remove(id); return fail(error, lineNo, "duplicate CNIC"); }
            cur = g;
            guestsRead++;
        } else if (line[0] == 'S') {
            if (!cur) return fail(error, lineNo, "a stay line comes before any guest");
            if (countPipes(body) != 6) return fail(error, lineNo, "a stay line needs 7 fields");
            int bid, room, in1, out1;
            double gross, disc;
            if (!parseInt(nextField(body, pos), bid) || bid < 1 || bid >= nextB)
                return fail(error, lineNo, "bad booking ID");
            if (!parseInt(nextField(body, pos), room)) return fail(error, lineNo, "bad room number");
            if (!parseInt(nextField(body, pos), in1)) return fail(error, lineNo, "bad check-in day");
            if (!parseInt(nextField(body, pos), out1) || out1 <= in1)
                return fail(error, lineNo, "check-out must be after check-in");
            string status = nextField(body, pos);
            if (!validStatus(status)) return fail(error, lineNo, "bad stay status");
            if (!parseDouble(nextField(body, pos), gross) || gross < 0 ||
                !parseDouble(nextField(body, pos), disc) || disc < 0 || disc > gross)
                return fail(error, lineNo, "bad stay amounts");
            RoomNode* r = rl.findRoom(room);
            if (!r) return fail(error, lineNo, "room " + to_string(room) + " does not exist");
            if (cur->findStay(bid)) return fail(error, lineNo, "duplicate booking ID for this guest");
            if (status != "Cancelled") {   // Booked and Completed block the room
                if (!r->stays.isFree(in1, out1)) return fail(error, lineNo, "this stay overlaps another stay");
                r->stays.insert(in1, out1, bid);
            }
            StayNode* s = cur->addStay(bid, room, in1, out1, gross, disc);
            s->status = status;
        } else if (line[0] == 'C') {
            if (!cur) return fail(error, lineNo, "a charge line comes before any guest");
            if (countPipes(body) < 2) return fail(error, lineNo, "a charge line needs 3 fields");
            int day;
            double amount;
            if (!parseInt(nextField(body, pos), day) || day < 1) return fail(error, lineNo, "bad charge day");
            if (!parseDouble(nextField(body, pos), amount)) return fail(error, lineNo, "bad charge amount");
            string desc = body.substr(pos);
            if (desc.empty()) return fail(error, lineNo, "empty charge description");
            cur->addCharge(desc, amount, day);
        } else {
            return fail(error, lineNo, "unknown line type");
        }
    }
    if (guestsRead != guestTotal) return fail(error, lineNo, "the GUESTS count does not match the guests in the file");

    // housekeeping requests
    for (int i = 0; i < hkTotal; i++) {
        if (!nextLine(in, line, lineNo) || line.length() < 3 || line[0] != 'H' || line[1] != ' ')
            return fail(error, lineNo, "expected a housekeeping line");
        string body = line.substr(2);
        if (countPipes(body) != 2) return fail(error, lineNo, "a housekeeping line needs 3 fields");
        size_t pos = 0;
        int room, day;
        if (!parseInt(nextField(body, pos), room) || !rl.findRoom(room))
            return fail(error, lineNo, "housekeeping request for an unknown room");
        string type = nextField(body, pos);
        bool typeOk = false;
        for (int t = 0; t < NUM_REQUEST_TYPES; t++)
            if (type == REQUEST_TYPES[t]) typeOk = true;
        if (!typeOk) return fail(error, lineNo, "bad housekeeping request type");
        if (!parseInt(nextField(body, pos), day) || day < 1) return fail(error, lineNo, "bad request day");
        hk.addRequest(room, type, day);
    }
    if (!nextLine(in, line, lineNo) || line != "END") return fail(error, lineNo, "expected END");
    return true;
}

// ---------- load ----------
// The file is read twice. First into temporary structures: if any line is
// wrong, nothing in memory changes. Only then is everything cleared (hash
// table before the guest tree) and the file is read again into the real data.
bool HotelManager::loadFromFile(const string& path) {
    string error;
    {
        GuestAVL tmpGuests;
        CnicHashTable tmpIndex;
        RoomList tmpRooms;
        HousekeepingQueue tmpHk;
        int g = 0, b = 0;
        populateRooms(tmpRooms);
        if (!parseFile(path, tmpGuests, tmpIndex, tmpRooms, tmpHk, g, b, error)) {
            cout << "  Load failed. " << error << "\n"
                 << "  Nothing was changed.\n";
            return false;
        }
    }                                      // temporaries are freed here

    cnicIndex.clear();                     // hash table first (points at guests)
    guests.clear();
    rooms.clearAllStays();
    housekeeping.clear();
    if (!parseFile(path, guests, cnicIndex, rooms, housekeeping,
                   nextGuestID, nextBookingID, error)) {
        cout << "  The file changed while loading: " << error << "\n";
        return false;
    }
    cout << "  Loaded " << guests.getCount() << " guests and "
         << housekeeping.getCount() << " housekeeping request(s) from \""
         << path << "\".\n";
    return true;
}
