// Utils.cpp - implementation of the helpers declared in Utils.h
#include "Utils.h"
#include <cmath>
#include <ctime>
#include <cstdlib>
#include <cctype>

const string TYPE_NAMES[NUM_TYPES] = {"Basic", "Business Class",
                                      "Premium Class", "Premium Suite"};
const double TYPE_RATES[NUM_TYPES] = {5000, 8000, 12000, 20000};
const int ROOMS_PER_TYPE[NUM_TYPES] = {15, 10, 8, 2};
const int FIRST_ROOM[NUM_TYPES] = {101, 201, 301, 401};

const string SERVICE_NAMES[NUM_SERVICES] = {"Food", "Laundry", "Minibar",
                                            "Room service", "Miscellaneous"};
const double SERVICE_PRICES[NUM_SERVICES] = {1500, 800, 1000, 500, 500};

const string REQUEST_TYPES[NUM_REQUEST_TYPES] = {"Cleaning", "Towels",
                                                 "Maintenance"};

const string CHECK_TIME = "12:00 PM";
const string DEFAULT_FILE = "hotel_data.txt";
const string MONTH_NAMES[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

// ---------- Text helpers ----------
string fixedNum(double value, int decimals) {
    bool negative = value < 0;
    if (negative) value = -value;
    long long scale = 1;
    for (int i = 0; i < decimals; i++) scale *= 10;
    long long units = llround(value * (double)scale);
    string s = (negative && units != 0) ? "-" : "";
    s += to_string(units / scale);
    if (decimals > 0) {
        string frac = to_string(units % scale);
        while ((int)frac.length() < decimals) frac = "0" + frac;
        s += "." + frac;
    }
    return s;
}

string money(double amount) { return fixedNum(amount, 2); }

string pad(const string& text, size_t width) {
    string t = text;
    while (t.length() < width) t += " ";
    return t;
}

string trim(const string& text) {
    size_t a = 0, b = text.length();
    while (a < b && isspace((unsigned char)text[a])) a++;
    while (b > a && isspace((unsigned char)text[b - 1])) b--;
    return text.substr(a, b - a);
}

bool parseInt(const string& text, int& value) {
    if (text.empty() || text.length() > 10) return false;
    size_t i = 0;
    bool negative = false;
    if (text[0] == '-') {
        negative = true;
        i = 1;
        if (text.length() == 1) return false;
    }
    long long v = 0;
    for (; i < text.length(); i++) {
        if (text[i] < '0' || text[i] > '9') return false;
        v = v * 10 + (text[i] - '0');
    }
    if (negative) v = -v;
    if (v > 2147483647LL || v < -2147483647LL) return false;
    value = (int)v;
    return true;
}

bool parseDouble(const string& text, double& value) {
    if (text.empty()) return false;
    for (size_t i = 0; i < text.length(); i++) {
        char c = text[i];
        if (!((c >= '0' && c <= '9') || c == '.' || c == '-')) return false;
    }
    char* end = nullptr;
    double v = strtod(text.c_str(), &end);
    if (*end != '\0') return false;
    value = v;
    return true;
}

// ---------- Calendar helpers ----------
bool isLeapYear(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int daysInMonth(int y, int m) {
    static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (m == 2 && isLeapYear(y)) ? 29 : d[m - 1];
}

// Calendar date -> day number (days since 1 January 1970)
int dateToSerial(int y, int m, int d) {
    y -= (m <= 2) ? 1 : 0;
    int era = (y >= 0 ? y : y - 399) / 400;
    int yoe = y - era * 400;
    int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

// Day number -> calendar date
void serialToDate(int serial, int& y, int& m, int& d) {
    int z = serial + 719468;
    int era = (z >= 0 ? z : z - 146096) / 146097;
    int doe = z - era * 146097;
    int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    y = yoe + era * 400;
    int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    int mp = (5 * doy + 2) / 153;
    d = doy - (153 * mp + 2) / 5 + 1;
    m = mp + (mp < 10 ? 3 : -9);
    if (m <= 2) y++;
}

string dateString(int serial) {
    int y, m, d;
    serialToDate(serial, y, m, d);
    return (d < 10 ? "0" : "") + to_string(d) + " " + MONTH_NAMES[m - 1] +
           " " + to_string(y);
}

string stamp(int serial) { return dateString(serial) + ", " + CHECK_TIME; }

int today() {
    time_t now = time(nullptr);
    tm t;
#if defined(_WIN32)
    localtime_s(&t, &now);                 // Visual Studio / MinGW
#else
    localtime_r(&now, &t);                 // g++ on Linux
#endif
    return dateToSerial(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
}

int windowEnd() { return today() + WINDOW_DAYS; }

// Reads DD-MM-YYYY (one separator between the parts: - / . or space)
bool parseDate(const string& rawText, int& serial, string& error) {
    string raw = trim(rawText);
    const string format = "Use the format DD-MM-YYYY, e.g. 25-10-2026.";
    int parts[3] = {0, 0, 0};
    int np = 0;
    bool inNumber = false;
    for (size_t i = 0; i < raw.length(); i++) {
        char c = raw[i];
        if (c >= '0' && c <= '9') {
            if (!inNumber) {
                if (np == 3) { error = format; return false; }
                np++;
                inNumber = true;
            }
            parts[np - 1] = parts[np - 1] * 10 + (c - '0');
            if (parts[np - 1] > 100000) { error = format; return false; }
        } else if (c == '-' || c == '/' || c == '.' || c == ' ') {
            if (!inNumber) { error = format; return false; }  // leading/double
            inNumber = false;
        } else {
            error = format;
            return false;
        }
    }
    if (np != 3 || !inNumber) { error = format; return false; }
    int d = parts[0], m = parts[1], y = parts[2];
    if (y < MIN_YEAR || y > MAX_YEAR) {
        error = "Year must be between " + to_string(MIN_YEAR) + " and " +
                to_string(MAX_YEAR) + ".";
        return false;
    }
    if (m < 1 || m > 12) { error = "Month must be from 1 to 12."; return false; }
    if (d < 1 || d > daysInMonth(y, m)) {
        error = MONTH_NAMES[m - 1] + " " + to_string(y) + " has only " +
                to_string(daysInMonth(y, m)) + " days.";
        return false;
    }
    serial = dateToSerial(y, m, d);
    return true;
}

string periodText(int from, int to) {
    return "    " + dateString(from) + " -> " + dateString(to) + "\n";
}

// ---------- Input validation ----------
static bool isUnicodeDash(const string& s, size_t i) {   // en dash, em dash, minus
    if (i + 2 >= s.length()) return false;
    unsigned char a = s[i], b = s[i + 1], c = s[i + 2];
    return a == 0xE2 && ((b == 0x80 && (c == 0x93 || c == 0x94)) ||
                         (b == 0x88 && c == 0x92));
}

// Keeps digits, skips dashes and spaces, rejects anything else
static bool extractDigits(const string& raw, string& digits,
                          const string& label, string& error) {
    digits = "";
    for (size_t i = 0; i < raw.length(); i++) {
        char c = raw[i];
        if (c >= '0' && c <= '9') digits += c;
        else if (c == '-' || c == ' ') continue;
        else if (isUnicodeDash(raw, i)) i += 2;
        else {
            error = label + " can only contain digits and dashes.";
            return false;
        }
    }
    return true;
}

bool normalizeCnic(const string& raw, string& out, string& error) {
    if (!extractDigits(raw, out, "CNIC", error)) return false;
    if (out.length() != 13) {
        error = "CNIC must have exactly 13 digits (you entered " +
                to_string(out.length()) + ").";
        return false;
    }
    return true;
}

bool normalizePhone(const string& raw, string& out, string& error) {
    if (!extractDigits(raw, out, "Phone number", error)) return false;
    if (out.length() != 11) {
        error = "Phone number must have exactly 11 digits (you entered " +
                to_string(out.length()) + ").";
        return false;
    }
    if (out[0] != '0' || out[1] != '3') {
        error = "Phone number must start with 03, e.g. 0300-1234567.";
        return false;
    }
    return true;
}

// ---------- Console input ----------
string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) {
        cout << "\nInput closed. Exiting.\n";
        exit(0);
    }
    return s;
}

string readNonEmpty(const string& prompt) {
    while (true) {
        string s = trim(readLine(prompt));
        if (!s.empty()) return s;
        cout << "  Value cannot be empty.\n";
    }
}

string readName(const string& prompt) {
    while (true) {
        string s = trim(readLine(prompt));
        bool ok = true;
        for (size_t i = 0; i < s.length(); i++)
            if (s[i] == '|' || (unsigned char)s[i] < 32) ok = false;
        if (s.empty()) cout << "  Name cannot be empty.\n";
        else if (!ok) cout << "  Name cannot contain the | character.\n";
        else if ((int)s.length() > MAX_NAME_LEN)
            cout << "  Name can have at most " << MAX_NAME_LEN
                 << " characters.\n";
        else return s;
    }
}

int readInt(const string& prompt, int minV, int maxV) {
    while (true) {
        string s = trim(readLine(prompt));
        bool ok = !s.empty() && s.length() <= 9;
        for (size_t i = 0; i < s.length() && ok; i++)
            if (s[i] < '0' || s[i] > '9') ok = false;
        if (ok) {
            int v = atoi(s.c_str());
            if (v >= minV && v <= maxV) return v;
        }
        cout << "  Enter a whole number from " << minV << " to " << maxV << ".\n";
    }
}

bool readYesNo(const string& prompt) {
    while (true) {
        string s = trim(readLine(prompt));
        if (s == "y" || s == "Y") return true;
        if (s == "n" || s == "N") return false;
        cout << "  Please type y or n.\n";
    }
}

int readMenuChoice(const string& prompt, int maxV) {
    while (true) {
        string s = trim(readLine(prompt));
        if (s == "r" || s == "R") return -1;
        bool ok = !s.empty() && s.length() <= 9;
        for (size_t i = 0; i < s.length() && ok; i++)
            if (s[i] < '0' || s[i] > '9') ok = false;
        if (ok) {
            int v = atoi(s.c_str());
            if (v >= 1 && v <= maxV) return v;
        }
        cout << "  Enter a number from 1 to " << maxV
             << ", or r to return.\n";
    }
}

bool askCnic(const string& prompt, string& cnic) {
    while (true) {
        string raw = trim(readLine(prompt));
        if (raw.empty()) { cout << "  Cancelled.\n"; return false; }
        string error;
        if (normalizeCnic(raw, cnic, error)) return true;
        cout << "  " << error << "\n";
    }
}

bool askPhone(const string& prompt, string& phone) {
    while (true) {
        string raw = trim(readLine(prompt));
        if (raw.empty()) { cout << "  Cancelled.\n"; return false; }
        string error;
        if (normalizePhone(raw, phone, error)) return true;
        cout << "  " << error << "\n";
    }
}

bool askDate(const string& prompt, int& serial) {
    while (true) {
        string raw = trim(readLine(prompt));
        if (raw.empty()) { cout << "  Cancelled.\n"; return false; }
        string error;
        if (parseDate(raw, serial, error)) return true;
        cout << "  " << error << "\n";
    }
}

// Asks check-in date and nights; keeps the stay inside the booking window
bool askStay(int& checkIn, int& nights) {
    int last = windowEnd();
    while (true) {
        if (!askDate("Check-in date (DD-MM-YYYY, " + CHECK_TIME +
                     ", Enter to cancel): ", checkIn)) return false;
        if (checkIn < today()) {
            cout << "  Check-in cannot be before today ("
                 << dateString(today()) << ").\n";
        } else if (checkIn >= last) {
            cout << "  Check-in must be before " << dateString(last) << ".\n";
        } else {
            break;
        }
    }
    int maxNights = last - checkIn;
    nights = readInt("Number of nights (1-" + to_string(maxNights) + "): ",
                     1, maxNights);
    return true;
}
