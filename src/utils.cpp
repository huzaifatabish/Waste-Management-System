// utils.cpp - input validation, conversions, string helpers and colored messages.
#include <iostream>
#include <sstream> //It allows us to convert between numbers and strings.
#include <iomanip>
#include <stdexcept> //Provides standard exception classes,like invalid_argument.
#include <cstdlib> //Provides general-purpose functions.(like exit(0); the terminates the entire program)
#include <cctype> //Provides character-handling functions.(like isspace(),checks if a character is whitespace and tolower())
#include "common.h"
#include "colors.h"
#include "utils.h"
#include "storage.h"

#ifdef _WIN32 //If this program is being compiled for Windows, include the following code.
#include <windows.h> //It provides Windows-specific tools.
#endif

// ======================= Colors =======================

// Windows consoles ignore ANSI color codes by default, so this turns that support on once at startup.
void enableColors() {
#ifdef _WIN32
    // ENABLE_VIRTUAL_TERMINAL_PROCESSING = 0x0004 lets cmd/PowerShell understand \033[...m
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);  // handle (reference) to the console window we print to
    DWORD mode = 0;
    if (GetConsoleMode(console, &mode)) {  // read the current settings first, so we only add a flag
        SetConsoleMode(console, mode | 0x0004);  // bitwise OR keeps the old flags and switches this one on
    }
#endif
}

// ======================= String helpers =======================

// Removes spaces/tabs from both ends, so " Karachi " and "Karachi" are treated the same.
string trim(const string& text) {
    int start = 0;
    int end = (int)text.length() - 1;
    while (start <= end && isspace((unsigned char)text[start])) start++;  // cast to unsigned char: isspace() misbehaves on negative chars
    while (end >= start && isspace((unsigned char)text[end])) end--;
    return text.substr(start, end - start + 1);  // substr(position, length) copies just the middle part
}

// Returns a lowercase copy so searches and comparisons ignore capital letters.
string toLower(const string& text) {
    string result = text;
    for (int i = 0; i < (int)result.length(); i++) {
        result[i] = (char)tolower((unsigned char)result[i]);
    }
    return result;
}

// Replaces commas with spaces, because a comma inside a name would break our comma-separated files.
string sanitize(const string& text) {
    string result = text;
    for (int i = 0; i < (int)result.length(); i++) {
        if (result[i] == ',') result[i] = ' ';
    }
    return result;
}

// True if `part` appears anywhere in `text`, ignoring case. Used by every "search by name" option.
bool containsIgnoreCase(const string& text, const string& part) {
    return toLower(text).find(toLower(part)) != string::npos;  // find() returns string::npos when nothing is found
}

// Shortens text that is too long for its table column (adds ".."), so columns stay aligned.
string fit(const string& text, int width) {
    if ((int)text.length() <= width) return text;
    return text.substr(0, width - 2) + "..";
}

// Splits one CSV line like "a,b,c" into fields[] and returns how many fields it found.
// The count lets the loaders reject lines with the wrong number of columns.
int splitCSV(const string& line, string fields[], int maxFields) {
    stringstream ss(line);  // wrap the line in a stream so getline can read it piece by piece
    string field;
    int count = 0;
    while (getline(ss, field, ',') && count < maxFields) {  // 3rd argument: stop at each comma instead of at newline
        fields[count++] = trim(field);
    }
    // a trailing comma means one more (empty) field
    if (!line.empty() && line[line.length() - 1] == ',' && count < maxFields) {
        fields[count++] = "";
    }
    return count;
}

// ======================= Conversions =======================
// (Written by hand because MinGW GCC 6.3 has no std::stoi / std::stof / std::to_string.)

// Converts text to an int, throwing invalid_argument if it isn't a clean whole number.
// Throwing lets the caller decide what to do: ask the user again, or skip a bad file line.
int toInt(const string& text) {
    stringstream ss(trim(text));
    int value;
    char extra; //It is used to check whether unexpected characters remain after reading the integer.(for this case 125abc)
    if (!(ss >> value) || (ss >> extra)) {
        throw invalid_argument("not a whole number: '" + text + "'");  // throw jumps straight to the caller's catch block
    }
    return value;
}

// Same as toInt() but for decimal numbers, like quantities and capacities.
double toDouble(const string& text) {
    stringstream ss(trim(text));
    double value;
    char extra;
    if (!(ss >> value) || (ss >> extra)) {
        throw invalid_argument("not a number: '" + text + "'");
    }
    return value;
}

// Turns an int into a string so it can be joined into messages with +.
string toStr(int value) {
    stringstream ss;
    ss << value; //Inserts the integer into the stringstream.
    return ss.str(); //str() extracts the contents of the stringstream as a string.
}

// Double version with a fixed number of decimals, so 12.5 prints as "12.5" not "12.500000".
string toStr(double value, int decimals) {
    stringstream ss;
    ss << fixed << setprecision(decimals) << value;  // fixed + setprecision(n) = exactly n digits after the point
    return ss.str();
}

// ======================= Colored messages =======================

// Prints a highlighted heading bar, used at the top of every menu and screen.
void printTitle(const string& title) {
    cout << "\n" << BG_GRAY << BOLD << WHITE << "  " << title << "  " << RESET << "\n";
}

// Short colored status messages, so success, errors, warnings and info look the same everywhere.
void printOK(const string& msg)    { cout << GREEN  << "[OK] "    << RESET << msg << "\n"; }
void printError(const string& msg) { cout << RED    << "[ERROR] " << RESET << msg << "\n"; }
void printWarn(const string& msg)  { cout << YELLOW << "[WARN] "  << RESET << msg << "\n"; }
void printInfo(const string& msg)  { cout << BLUE   << "[INFO] "  << RESET << msg << "\n"; }

// Draws a horizontal separator line, mainly under table headers.
void printLine(int length, char ch) {
    cout << GRAY << string(length, ch) << RESET << "\n";  // string(n, ch) builds a string of n copies of ch
}

// Builds a text progress bar like "#####....." from a percentage, since a console can't draw charts.
string bar(double percent, int width) {
    if (percent < 0) percent = 0;  // clamp to 0..100 so the bar never goes past its width
    if (percent > 100) percent = 100;
    int filled = (int)(percent / 100.0 * width + 0.5);  // + 0.5 rounds to the nearest character instead of always down
    return string(filled, '#') + string(width - filled, '.');
}

// Traffic-light color for usage figures: green is fine, yellow is filling up, red is nearly full.
string percentColor(double percent) {
    if (percent >= 90) return RED;
    if (percent >= 70) return YELLOW;
    return GREEN;
}

// ======================= Categories =======================

// Converts a category number (the enum value stored in files) into its readable name.
string categoryName(int category) {
    const string names[NUM_CATEGORIES] = {
        "Plastic", "Paper", "Glass", "Metal", "Organic", "E-waste", "Other"
    };
    if (category < 0 || category >= NUM_CATEGORIES) return "Unknown";  // guard against bad numbers from a damaged file
    return names[category];
}

// Gives each category its own color so it is easy to spot in long tables.
string categoryColor(int category) {
    switch (category) {
        case PLASTIC: return CYAN;
        case PAPER:   return WHITE;
        case GLASS:   return BLUE;
        case METAL:   return GRAY;
        case ORGANIC: return GREEN;
        case EWASTE:  return MAGENTA;
        default:      return YELLOW;
    }
}

// Turns a category name from the CSV (any capitalisation) back into its enum number; -1 if unknown.
int parseCategory(const string& name) {
    string n = toLower(trim(name));
    for (int c = 0; c < NUM_CATEGORIES; c++) {
        if (n == toLower(categoryName(c))) return c;
    }
    if (n == "ewaste" || n == "e waste") return EWASTE;  // accept other common spellings of E-waste
    return -1;
}

// ======================= Safe input =======================

// All keyboard input goes through here: it re-asks on empty input and removes commas,
// so bad text never reaches the records. allowEmpty defaults to false (set in utils.h).
string readLine(const string& prompt, bool allowEmpty) {
    string text;
    while (true) {
        cout << CYAN << prompt << RESET;
        if (!getline(cin, text)) {  // getline reads the whole line, spaces included; fails only when input ends
            // input stream closed (Ctrl+Z / end of a piped file): save and quit cleanly
            cout << "\n";
            printWarn("Input ended. Saving records and exiting.");
            saveAll();
            exit(0);  // exit() from <cstdlib> ends the whole program right here
        }
        text = sanitize(trim(text));
        if (!text.empty() || allowEmpty) return text;
        printError("This field cannot be empty.");
    }
}

// Keeps asking until a valid whole number is typed. Plain cin >> would get stuck on input like "abc".
int readInt(const string& prompt) {
    while (true) {
        string text = readLine(prompt);
        try {
            return toInt(text); //toInt() throws the exception.
        } catch (invalid_argument&) {
            printError("Please enter a whole number.");
        }
    }
}

// Like readInt() but the number must be between low and high. Used for every menu choice.
int readIntRange(const string& prompt, int low, int high) {
    while (true) {
        int value = readInt(prompt);
        if (value >= low && value <= high) return value;
        printError("Enter a number from " + toStr(low) + " to " + toStr(high) + ".");
    }
}

// Reads a number greater than 0, for values that can never be zero (quantity, capacity).
double readPositiveDouble(const string& prompt) {
    while (true) {
        string text = readLine(prompt);
        try {
            double value = toDouble(text);
            if (value > 0) return value;
            printError("Value must be greater than 0.");
        } catch (invalid_argument&) {
            printError("Please enter a number, e.g. 12.5");
        }
    }
}

// Reads a number that may be 0 but not negative (e.g. processed or recovered tons).
double readNonNegativeDouble(const string& prompt) {
    while (true) {
        string text = readLine(prompt);
        try {
            double value = toDouble(text);
            if (value >= 0) return value;
            printError("Value cannot be negative.");
        } catch (invalid_argument&) {
            printError("Please enter a number, e.g. 12.5");
        }
    }
}

// Asks a y/n question and returns true for yes. Accepts y, yes, n or no in any case.
bool readYesNo(const string& prompt) {
    while (true) {
        string answer = toLower(readLine(prompt + " (y/n): "));
        if (answer == "y" || answer == "yes") return true;
        if (answer == "n" || answer == "no") return false;
        printError("Type y or n.");
    }
}

// Shows the numbered category list and returns the user's pick as a Category.
Category readCategory() {
    cout << "  ";
    for (int c = 0; c < NUM_CATEGORIES; c++) {
        cout << YELLOW << (c + 1) << RESET << "-" << categoryColor(c) << categoryName(c) << RESET << "  ";
    }
    cout << "\n";
    int choice = readIntRange("Category (1-" + toStr((int)NUM_CATEGORIES) + "): ", 1, NUM_CATEGORIES);
    return (Category)(choice - 1);  // menu starts at 1, enum at 0; then cast the int to Category
}

// Waits for Enter so the user can read the output before the menu is shown again.
void pauseScreen() {
    readLine("Press Enter to continue...", true);
}
