// facility.cpp - recycling plants, composting centers, sorting centers and landfills.
#include <iostream>
#include <iomanip>
#include "common.h"
#include "colors.h"
#include "utils.h"
#include "storage.h"
#include "facility.h"

const int NUM_TYPES = 4;
const string FACILITY_TYPES[NUM_TYPES] = { "Recycling", "Composting", "Sorting", "Landfill" };  // the only facility types allowed

// Returns the array index of the facility with this ID, or -1 if not found.
int findFacilityById(int id) {
    for (int i = 0; i < facilityCount; i++) {
        if (facilities[i].id == id) return i;
    }
    return -1;
}

// Returns a pointer to the facility with the highest usage (load / capacity),
// or nullptr when there are no facilities. The pointer points into the facilities[] array.
Facility* findFullestFacility() {
    Facility* best = nullptr;
    for (Facility* p = facilities; p < facilities + facilityCount; p++) {  // moving pointer walks the array
        if (best == nullptr || p->currentLoad / p->capacity > best->currentLoad / best->capacity) {
            best = p;
        }
    }
    return best;
}

// Builds a short list of accepted categories (first 3 letters each) to fit the table's last column.
static string supportedList(const Facility& f) {
    string list;
    for (int c = 0; c < NUM_CATEGORIES; c++) { // NUM_CATEGORIES is 7 (the last enum value)
        if (f.supports[c]) {
            if (!list.empty()) list += " ";//if the list already contains a category, add a space before adding the next one.
            list += categoryColor(c) + categoryName(c).substr(0, 3) + RESET;  // substr(0, 3) keeps the first 3 letters: "Pla", "Pap"...
        }
    }
    return list;
}

// Column titles for facility tables.
void printFacilityHeader() {
    cout << BOLD << WHITE << left << setw(6) << "ID" << setw(26) << "Name" << setw(11) << "Type"
         << setw(12) << "City" << right << setw(9) << "Load" << setw(10) << "Capacity"
         << setw(8) << "Used" << "  " << left << "Accepts" << RESET << "\n";
    printLine(100);
}

// Prints one facility as a row, including how full it is as a percentage of capacity.
void printFacilityRow(const Facility& f) {
    double used = (f.capacity > 0) ? f.currentLoad / f.capacity * 100.0 : 0;  // ternary avoids dividing by zero
    cout << YELLOW << left << setw(6) << f.id << RESET
         << setw(26) << fit(f.name, 25) << MAGENTA << setw(11) << f.type << RESET
         << setw(12) << fit(f.city, 11) << right << fixed << setprecision(1)
         << setw(9) << f.currentLoad << setw(10) << f.capacity
         << percentColor(used) << setw(7) << used << "%" << RESET << "  " << supportedList(f) << "\n";
}

// Asks y/n for each category until at least one is accepted. f is a pointer to the
// caller's facility, so the answers are written straight into it.
static void readSupportedCategories(Facility* f) {
    bool any;
    do {
        any = false;
        cout << "Supported categories:\n";
        for (int c = 0; c < NUM_CATEGORIES; c++) {
            f->supports[c] = readYesNo("  " + categoryColor(c) + categoryName(c) + RESET);
            if (f->supports[c]) any = true;
        }
        if (!any) printError("A facility must accept at least one category.");
    } while (!any);  // ask the whole round again if nothing was picked
}

// Shows the 4 facility types as a numbered list and returns the chosen type's name.
static string readFacilityType() {
    cout << "  ";
    for (int t = 0; t < NUM_TYPES; t++) cout << YELLOW << (t + 1) << RESET << "-" << FACILITY_TYPES[t] << "  ";
    cout << "\n";
    return FACILITY_TYPES[readIntRange("Type (1-4): ", 1, NUM_TYPES) - 1]; // menu is 1-4 but array indexes are 0-3, hence the - 1
}

// Adds a facility. Landfills automatically accept every category, other types choose theirs.
// A new facility always starts empty (load 0).
static void addFacility() {
    printTitle("Add Facility");
    if (facilityCount >= MAX_FACILITIES) { printError("Storage full."); return; }

    Facility f;
    f.id = readInt("Facility ID: ");
    while (f.id <= 0 || findFacilityById(f.id) != -1) {
        if (f.id <= 0) printError("ID must be positive.");
        else printError("Facility " + toStr(f.id) + " already exists.");
        f.id = readInt("Enter a different ID: ");
    }
    f.name = readLine("Name: ");
    f.type = readFacilityType();
    f.city = readLine("City: ");

    if (f.type == "Landfill") {
        for (int c = 0; c < NUM_CATEGORIES; c++) f.supports[c] = true;
        printInfo("Landfills accept every category (used only when no recycling option fits).");
    } else {
        readSupportedCategories(&f);
        if (f.type == "Composting" && !f.supports[ORGANIC]) {
            printWarn("A composting facility that does not accept Organic waste is unusual.");
        }
    }
    f.capacity = readPositiveDouble("Processing capacity (tons): ");
    f.currentLoad = 0;

    facilities[facilityCount++] = f;
    saveFacilities();
    printOK("Facility " + toStr(f.id) + " added. Capacity " + toStr(f.capacity) + " t, load 0.0 t.");
}


// Deletes a facility, but only if it is empty and no collection or batch refers to it,
// so no record is left pointing at a facility that no longer exists.
static void deleteFacility() {
    printTitle("Delete Facility");
    if (facilityCount == 0) { printInfo("No facilities yet."); return; }

    int id = readInt("Facility ID: ");
    int idx = findFacilityById(id);
    if (idx == -1) { printError("Facility " + toStr(id) + " not found."); return; }

    Facility& f = facilities[idx];
    printFacilityHeader();
    printFacilityRow(f);

    if (f.currentLoad > 0) {
        printError("Facility still holds " + toStr(f.currentLoad) + " t of waste. Process it first.");
        return;
    }
    int linkedCollections = 0;
    for (int i = 0; i < collectionCount; i++) {
        if (collections[i].allocatedFacilityId == id) linkedCollections++;
    }
    int linkedBatches = 0;
    for (int i = 0; i < batchCount; i++) {
        if (batches[i].facilityId == id) linkedBatches++;
    }
    if (linkedCollections > 0 || linkedBatches > 0) {
        printError("Cannot delete: " + toStr(linkedCollections) + " collection(s) and " +
                   toStr(linkedBatches) + " recycling batch(es) refer to this facility.");
        return;
    }

    if (!readYesNo("Delete facility " + toStr(id) + " (" + f.name + ")?")) {
        printInfo("Deletion cancelled.");
        return;
    }

    string name = f.name;                            // f is overwritten by the shift below
    for (int i = idx; i < facilityCount - 1; i++) {  // close the gap in the array
        facilities[i] = facilities[i + 1];
    }
    facilityCount--;

    if (saveFacilities()) printOK("Facility " + toStr(id) + " (" + name + ") deleted.");
    else printError("Facility removed from memory, but saving facilities.txt failed.");
}

// Lists all facilities with their load, capacity and accepted categories.
static void viewFacilities() {
    printTitle("All Facilities (" + toStr(facilityCount) + ")");
    if (facilityCount == 0) { printInfo("No facilities yet."); return; }
    printFacilityHeader();
    for (int i = 0; i < facilityCount; i++) printFacilityRow(facilities[i]);
}

// Finds facilities by ID, city or accepted category.
static void searchFacilities() {
    printTitle("Search Facilities");
    cout << YELLOW << "  1" << RESET << ". By ID   " << YELLOW << "2" << RESET << ". By city   "
         << YELLOW << "3" << RESET << ". By accepted category\n";
    int type = readIntRange("Search by: ", 1, 3);
    int id = 0, cat = 0;
    string city;
    if (type == 1) id = readInt("Facility ID: ");
    else if (type == 2) city = readLine("City (or part of it): ");
    else cat = readCategory();

    int found = 0;
    for (int i = 0; i < facilityCount; i++) {
        bool match = (type == 1 && facilities[i].id == id) ||  // only the chosen search type's condition can be true
                     (type == 2 && containsIgnoreCase(facilities[i].city, city)) ||
                     (type == 3 && facilities[i].supports[cat]);
        if (!match) continue;
        if (found == 0) printFacilityHeader();
        printFacilityRow(facilities[i]);
        found++;
    }
    if (found == 0) printWarn("No matching facility.");
}

// Edits one field of a facility. Capacity can't go below the current load, or it would be overfull.
static void updateFacility() {
    printTitle("Update Facility");
    int idx = findFacilityById(readInt("Facility ID: "));
    if (idx == -1) { printError("Facility not found."); return; }
    Facility& f = facilities[idx];
    printFacilityHeader();
    printFacilityRow(f);
    cout << YELLOW << "  1" << RESET << ". Name  " << YELLOW << "2" << RESET << ". City  "
         << YELLOW << "3" << RESET << ". Capacity  " << YELLOW << "4" << RESET << ". Accepted categories  "
         << YELLOW << "0" << RESET << ". Cancel\n";
    int field = readIntRange("Field to change: ", 0, 4);
    switch (field) {
        case 0: printInfo("No changes made."); return;
        case 1: f.name = readLine("New name: "); break;
        case 2: f.city = readLine("New city: "); break;
        case 3: {  // braces needed because a variable is declared inside this case
            double cap = readPositiveDouble("New capacity (tons): ");
            while (cap < f.currentLoad) {
                printError("Capacity cannot be below the current load (" + toStr(f.currentLoad) + " t).");
                cap = readPositiveDouble("New capacity (tons): ");
            }
            f.capacity = cap;
            break;
        }
        case 4:
            if (f.type == "Landfill") { printInfo("Landfills always accept every category."); return; }
            readSupportedCategories(&f);
            break;
    }
    saveFacilities();
    printOK("Facility " + toStr(f.id) + " updated.");
    printFacilityRow(f);
}

// Menu loop for facility management.
void facilityMenu() {
    int choice;
    do {
        printTitle("FACILITY MANAGEMENT");
        cout << YELLOW << "  1" << RESET << ". Add facility\n"
             << YELLOW << "  2" << RESET << ". View all facilities\n"
             << YELLOW << "  3" << RESET << ". Search facilities\n"
             << YELLOW << "  4" << RESET << ". Update facility\n"
             << YELLOW << "  5" << RESET << ". Delete facility\n"
             << YELLOW << "  0" << RESET << ". Back\n";
        choice = readIntRange("Enter choice: ", 0, 5);
        switch (choice) {
            case 1: addFacility(); break;
            case 2: viewFacilities(); break;
            case 3: searchFacilities(); break;
            case 4: updateFacility(); break;
            case 5: deleteFacility(); break;
        }
    } while (choice != 0);
}
