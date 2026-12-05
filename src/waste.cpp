// waste.cpp - waste classification: add, view, search, update and delete waste records.
#include <iostream>
#include <iomanip>
#include "common.h"
#include "colors.h"
#include "utils.h"
#include "storage.h"
#include "waste.h"

const int PAGE_SIZE = 20;  // rows shown before asking to continue

// Linear search for a record by ID; returns its array index, or -1 if not found.
// Returning the index (not a copy) lets callers edit or delete the record in place.
int findWasteById(int id) {
    for (int i = 0; i < wasteCount; i++) {
        if (wastes[i].id == id) return i;
    }
    return -1;
}

// Suggests the next free ID (highest ID + 1), so the user doesn't have to guess one.
int nextWasteId() {
    int maxId = 0;
    for (int i = 0; i < wasteCount; i++) {
        if (wastes[i].id > maxId) maxId = wastes[i].id;
    }
    return maxId + 1;
}

// Prints the column titles; kept separate so view and search share the same table layout.
void printWasteHeader() {
    cout << BOLD << WHITE << left << setw(7) << "ID" << setw(20) << "City" << setw(20) << "Zone/Country"  // left + setw(n) pads each column to a fixed width
         << setw(10) << "Category" << right << setw(14) << "Tons" << RESET << "\n";
    printLine(71);
}

// Prints one record as a table row. Takes a const reference so the struct isn't copied.
void printWasteRow(const WasteRecord& w) {
    cout << YELLOW << left << setw(7) << w.id << RESET
         << setw(20) << fit(w.city, 19) << setw(20) << fit(w.zone, 19)
         << categoryColor(w.category) << setw(10) << categoryName(w.category) << RESET
         << right << setw(14) << fixed << setprecision(1) << w.quantity << "\n";
}

// Pagination: pauses after every PAGE_SIZE rows so 993 records don't scroll off the screen.
// Returns false if the user types q to stop.
static bool nextPage(int shown) {
    if (shown > 0 && shown % PAGE_SIZE == 0) {  // % is the remainder, so this is true at 20, 40, 60...
        string answer = readLine("-- Enter for more, q to stop -- ", true);
        if (toLower(answer) == "q") return false;
    }
    return true;
}

// Lists every waste record page by page, with the total tonnage at the end.
void viewAllWaste() {
    printTitle("All Waste Records (" + toStr(wasteCount) + ")");
    if (wasteCount == 0) { printInfo("No waste records yet. Add one or import the dataset."); return; }
    printWasteHeader();
    double total = 0;
    for (int i = 0; i < wasteCount; i++) total += wastes[i].quantity;
    for (int i = 0; i < wasteCount; i++) {
        if (!nextPage(i)) break;
        printWasteRow(wastes[i]);
    }
    printLine(71);
    cout << BOLD << "Total: " << GREEN << fixed << setprecision(1) << total << " tons" << RESET << "\n";
}

// Reads a new record, makes sure its ID is unique, and saves the file straight away
// so nothing is lost if the program is closed unexpectedly.
static void addWaste() {
    printTitle("Add Waste Record");
    if (wasteCount >= MAX_WASTE) { printError("Storage full (" + toStr(MAX_WASTE) + " records)."); return; }

    WasteRecord w;
    cout << GRAY << "Suggested free ID: " << nextWasteId() << RESET << "\n";
    w.id = readInt("Waste ID: ");
    while (w.id <= 0 || findWasteById(w.id) != -1) {
        if (w.id <= 0) printError("ID must be positive.");
        else printError("ID " + toStr(w.id) + " already exists.");
        w.id = readInt("Enter a different ID: ");
    }
    w.city = readLine("City: ");
    w.zone = readLine("Zone: ");
    w.category = readCategory();
    w.quantity = readPositiveDouble("Quantity (tons): ");

    wastes[wasteCount++] = w;  // store in the next free slot, then increase the count
    saveWastes();
    printOK("Waste record " + toStr(w.id) + " added and saved.");
}

// Searches by ID, city, zone or category. Text searches match part of a name, ignoring case.
static void searchWaste() {
    printTitle("Search Waste Records");
    cout << YELLOW << "  1" << RESET << ". By ID   " << YELLOW << "2" << RESET << ". By city   "
         << YELLOW << "3" << RESET << ". By zone/country   " << YELLOW << "4" << RESET << ". By category\n";
    int type = readIntRange("Search by: ", 1, 4);

    int id = 0, cat = 0;
    string text;
    if (type == 1) id = readInt("Waste ID: ");
    else if (type == 2) text = readLine("City (or part of it): ");
    else if (type == 3) text = readLine("Zone/country (or part of it): ");
    else cat = readCategory();

    int found = 0;
    double total = 0;
    for (int i = 0; i < wasteCount; i++) {
        bool match = false;
        switch (type) {
            case 1: match = (wastes[i].id == id); break;
            case 2: match = containsIgnoreCase(wastes[i].city, text); break;
            case 3: match = containsIgnoreCase(wastes[i].zone, text); break;
            case 4: match = (wastes[i].category == cat); break;
        }
        if (!match) continue;
        if (found == 0) printWasteHeader();
        if (!nextPage(found)) break;
        printWasteRow(wastes[i]);
        found++;
        total += wastes[i].quantity;
    }
    if (found == 0) printWarn("No matching records found.");
    else printOK(toStr(found) + " record(s) shown, " + toStr(total) + " tons.");
}

// Changes one chosen field of an existing record, then saves the file.
static void updateWaste() {
    printTitle("Update Waste Record");
    int idx = findWasteById(readInt("Waste ID to update: "));
    if (idx == -1) { printError("Record not found."); return; }

    WasteRecord& w = wastes[idx];                   // reference: edits change the array itself
    printWasteHeader();
    printWasteRow(w);
    cout << YELLOW << "  1" << RESET << ". City  " << YELLOW << "2" << RESET << ". Zone  "
         << YELLOW << "3" << RESET << ". Category  " << YELLOW << "4" << RESET << ". Quantity  "
         << YELLOW << "0" << RESET << ". Cancel\n";
    int field = readIntRange("Field to change: ", 0, 4);
    switch (field) {
        case 0: printInfo("No changes made."); return;
        case 1: w.city = readLine("New city: "); break;
        case 2: w.zone = readLine("New zone: "); break;
        case 3: w.category = readCategory(); break;
        case 4: w.quantity = readPositiveDouble("New quantity (tons): "); break;
    }
    saveWastes();
    printOK("Record " + toStr(w.id) + " updated.");
    printWasteRow(w);
}

// Deletes a record after asking for confirmation. Arrays can't remove an element,
// so the records after it are shifted left to fill the gap.
static void deleteWaste() {
    printTitle("Delete Waste Record");
    int idx = findWasteById(readInt("Waste ID to delete: "));
    if (idx == -1) { printError("Record not found."); return; }
    printWasteHeader();
    printWasteRow(wastes[idx]);
    if (!readYesNo(RED + "Delete this record?" + RESET)) { printInfo("Not deleted."); return; }

    int id = wastes[idx].id;
    for (int i = idx; i < wasteCount - 1; i++) {  // Shift the remaining records to the left
        wastes[i] = wastes[i + 1];
    }
    wasteCount--;
    saveWastes();
    printOK("Record " + toStr(id) + " deleted.");
}

// Menu loop for the waste module; choosing 0 returns to the main menu.
void wasteMenu() {
    int choice;
    do {
        printTitle("WASTE CLASSIFICATION");
        cout << YELLOW << "  1" << RESET << ". Add waste record\n"
             << YELLOW << "  2" << RESET << ". View all records\n"
             << YELLOW << "  3" << RESET << ". Search records\n"
             << YELLOW << "  4" << RESET << ". Update a record\n"
             << YELLOW << "  5" << RESET << ". Delete a record\n"
             << YELLOW << "  0" << RESET << ". Back\n";
        choice = readIntRange("Enter choice: ", 0, 5);
        switch (choice) {
            case 1: addWaste(); break;
            case 2: viewAllWaste(); break;
            case 3: searchWaste(); break;
            case 4: updateWaste(); break;
            case 5: deleteWaste(); break;
        }
    } while (choice != 0);
}
