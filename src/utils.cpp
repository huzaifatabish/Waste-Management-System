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

void enableColors() {
#ifdef _WIN32
    // ENABLE_VIRTUAL_TERMINAL_PROCESSING = 0x0004 lets cmd/PowerShell understand \033[...m
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(console, &mode)) {
        SetConsoleMode(console, mode | 0x0004);
    }
#endif
}

// ======================= String helpers =======================

string trim(const string& text) {
    int start = 0;
    int end = (int)text.length() - 1;
    while (start <= end && isspace((unsigned char)text[start])) start++;
    while (end >= start && isspace((unsigned char)text[end])) end--;
    return text.substr(start, end - start + 1);
}

string toLower(const string& text) {
    string result = text;
    for (int i = 0; i < (int)result.length(); i++) {
        result[i] = (char)tolower((unsigned char)result[i]);
    }
    return result;
}

string sanitize(const string& text) {
    string result = text;
    for (int i = 0; i < (int)result.length(); i++) {
        if (result[i] == ',') result[i] = ' ';
    }
    return result;
}

bool containsIgnoreCase(const string& text, const string& part) {
    return toLower(text).find(toLower(part)) != string::npos;
}

string fit(const string& text, int width) {
    if ((int)text.length() <= width) return text;
    return text.substr(0, width - 2) + "..";
}

// Splits "a,b,c" into fields[]. Returns how many fields were found.
int splitCSV(const string& line, string fields[], int maxFields) {
    stringstream ss(line);
    string field;
    int count = 0;
    while (getline(ss, field, ',') && count < maxFields) {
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

int toInt(const string& text) {
    stringstream ss(trim(text));
    int value;
    char extra; //It is used to check whether unexpected characters remain after reading the integer.(for this case 125abc)
    if (!(ss >> value) || (ss >> extra)) {
        throw invalid_argument("not a whole number: '" + text + "'");
    }
    return value;
}

double toDouble(const string& text) {
    stringstream ss(trim(text));
    double value;
    char extra;
    if (!(ss >> value) || (ss >> extra)) {
        throw invalid_argument("not a number: '" + text + "'");
    }
    return value;
}

string toStr(int value) {
    stringstream ss;
    ss << value; //Inserts the integer into the stringstream.
    return ss.str(); //str() extracts the contents of the stringstream as a string.
}

string toStr(double value, int decimals) {
    stringstream ss;
    ss << fixed << setprecision(decimals) << value;
    return ss.str();
}

// ======================= Colored messages =======================

void printTitle(const string& title) {
    cout << "\n" << BG_GRAY << BOLD << WHITE << "  " << title << "  " << RESET << "\n";
}

void printOK(const string& msg)    { cout << GREEN  << "[OK] "    << RESET << msg << "\n"; }
void printError(const string& msg) { cout << RED    << "[ERROR] " << RESET << msg << "\n"; }
void printWarn(const string& msg)  { cout << YELLOW << "[WARN] "  << RESET << msg << "\n"; }
void printInfo(const string& msg)  { cout << BLUE   << "[INFO] "  << RESET << msg << "\n"; }

//Prints a horizontal separator line using a specified character and length.
void printLine(int length, char ch) {
    cout << GRAY << string(length, ch) << RESET << "\n";
}

//Creates a text-based progress bar based on a percentage.
string bar(double percent, int width) {
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    int filled = (int)(percent / 100.0 * width + 0.5);
    return string(filled, '#') + string(width - filled, '.');
}

//Returns a colour code based on the supplied percentage.
string percentColor(double percent) {
    if (percent >= 90) return RED;
    if (percent >= 70) return YELLOW;
    return GREEN;
}

// ======================= Categories =======================

string categoryName(int category) {
    const string names[NUM_CATEGORIES] = {
        "Plastic", "Paper", "Glass", "Metal", "Organic", "E-waste", "Other"
    };
    if (category < 0 || category >= NUM_CATEGORIES) return "Unknown";
    return names[category];
}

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

int parseCategory(const string& name) {
    string n = toLower(trim(name));
    for (int c = 0; c < NUM_CATEGORIES; c++) {
        if (n == toLower(categoryName(c))) return c;
    }
    if (n == "ewaste" || n == "e waste") return EWASTE;
    return -1;
}

// ======================= Safe input =======================

//In the prototype of this function(utils.h), We decalre allowEmpty as by default = false.
string readLine(const string& prompt, bool allowEmpty) {
    string text;
    while (true) {
        cout << CYAN << prompt << RESET;
        if (!getline(cin, text)) {
            // input stream closed (Ctrl+Z / end of a piped file): save and quit cleanly
            cout << "\n";
            printWarn("Input ended. Saving records and exiting.");
            saveAll();
            exit(0);
        }
        text = sanitize(trim(text));
        if (!text.empty() || allowEmpty) return text;
        printError("This field cannot be empty.");
    }
}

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

int readIntRange(const string& prompt, int low, int high) {
    while (true) {
        int value = readInt(prompt);
        if (value >= low && value <= high) return value;
        printError("Enter a number from " + toStr(low) + " to " + toStr(high) + ".");
    }
}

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

bool readYesNo(const string& prompt) {
    while (true) {
        string answer = toLower(readLine(prompt + " (y/n): "));
        if (answer == "y" || answer == "yes") return true;
        if (answer == "n" || answer == "no") return false;
        printError("Type y or n.");
    }
}

Category readCategory() {
    cout << "  ";
    for (int c = 0; c < NUM_CATEGORIES; c++) {
        cout << YELLOW << (c + 1) << RESET << "-" << categoryColor(c) << categoryName(c) << RESET << "  ";
    }
    cout << "\n";
    int choice = readIntRange("Category (1-" + toStr((int)NUM_CATEGORIES) + "): ", 1, NUM_CATEGORIES);
    return (Category)(choice - 1);
}

void pauseScreen() {
    readLine("Press Enter to continue...", true);
}
