// Utils.h - hotel settings, text helpers, calendar helpers and console input.
// Used by every other file of the project.
#ifndef UTILS_H
#define UTILS_H

#include <iostream>
#include <string>
using namespace std;

// ---------- Hotel settings ----------
const int NUM_TYPES = 4;
extern const string TYPE_NAMES[NUM_TYPES];     // Basic, Business Class, ...
extern const double TYPE_RATES[NUM_TYPES];     // nightly rate of each type
extern const int ROOMS_PER_TYPE[NUM_TYPES];    // 15, 10, 8, 2 (= 35 rooms)
extern const int FIRST_ROOM[NUM_TYPES];        // 101, 201, 301, 401

const int NUM_SERVICES = 5;
extern const string SERVICE_NAMES[NUM_SERVICES];
extern const double SERVICE_PRICES[NUM_SERVICES];

const int NUM_REQUEST_TYPES = 3;
extern const string REQUEST_TYPES[NUM_REQUEST_TYPES];   // housekeeping

const int WINDOW_DAYS = 365;                   // booking window from today
const int LONG_STAY_NIGHTS = 7;                // 7 nights or more ...
const double LONG_STAY_DISCOUNT = 0.10;        // ... get 10% off the room
const int MIN_YEAR = 2000, MAX_YEAR = 2100;
const int MAX_NAME_LEN = 40;
extern const string CHECK_TIME;                // "12:00 PM"
extern const string DEFAULT_FILE;              // "hotel_data.txt"
extern const string MONTH_NAMES[12];

// ---------- Text helpers ----------
string fixedNum(double value, int decimals);   // 12.5, 2 -> "12.50"
string money(double amount);                   // two decimals, e.g. 5000.00
string pad(const string& text, size_t width);  // right-pad with spaces
string trim(const string& text);               // remove spaces at both ends
bool parseInt(const string& text, int& value);          // whole number only
bool parseDouble(const string& text, double& value);    // digits, '.', '-'

// ---------- Calendar helpers (day number = days since 1970-01-01) ----------
bool isLeapYear(int y);
int daysInMonth(int y, int m);
int dateToSerial(int y, int m, int d);
void serialToDate(int serial, int& y, int& m, int& d);
string dateString(int serial);                 // 25 Oct 2026
string stamp(int serial);                      // 25 Oct 2026, 12:00 PM
int today();                                   // live date from the clock
int windowEnd();                               // today + WINDOW_DAYS
bool parseDate(const string& raw, int& serial, string& error);  // DD-MM-YYYY
string periodText(int from, int to);           // "    14 Nov 2026 -> 25 Nov 2026"

// ---------- Input validation ----------
bool normalizeCnic(const string& raw, string& out, string& error);
bool normalizePhone(const string& raw, string& out, string& error);

// ---------- Console input (every function repeats until the input is valid)
string readLine(const string& prompt);         // exits cleanly if input closes
string readNonEmpty(const string& prompt);
string readName(const string& prompt);         // non-empty, no '|', max length
int readInt(const string& prompt, int minV, int maxV);
bool readYesNo(const string& prompt);
int readMenuChoice(const string& prompt, int maxV);   // 1..maxV, or -1 for 'r'

// ask... functions: an empty line cancels and returns false
bool askCnic(const string& prompt, string& cnic);
bool askPhone(const string& prompt, string& phone);
bool askDate(const string& prompt, int& serial);
bool askStay(int& checkIn, int& nights);       // check-in date + nights

#endif
