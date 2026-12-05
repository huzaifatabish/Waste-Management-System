// allocation.cpp - sends completed collections to a compatible facility with free capacity.
// Rule: try recycling/composting/sorting facilities first; landfills only as a last resort.
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include "common.h"
#include "colors.h"
#include "utils.h"
#include "storage.h"
#include "allocation.h"
#include "collection.h"
#include "facility.h"

// Sends a completed collection to the first facility that accepts its category and has room.
// Returns that facility's index or -1; verbose=false keeps auto-allocate output short.
int allocateCollection(int ci, bool verbose) {
    CollectionRecord& c = collections[ci];
    if (!c.completed) {
        if (verbose) printError("Collection " + toStr(c.id) + " is still PENDING. Complete it first.");
        return -1;
    }
    if (c.allocatedFacilityId != -1) {
        if (verbose) printError("Collection " + toStr(c.id) + " is already allocated to facility " +
                                toStr(c.allocatedFacilityId) + ".");
        return -1;
    }

    if (verbose) cout << "Searching facilities that accept " << categoryColor(c.category)
                      << categoryName(c.category) << RESET << " (" << c.quantity << " t)...\n";
    int chosen = -1;
    // pass 0 = recycling-type facilities, pass 1 = landfills
    for (int pass = 0; pass < 2 && chosen == -1; pass++) {  // landfill pass runs only if pass 0 found nothing
        for (int i = 0; i < facilityCount; i++) {
            Facility& f = facilities[i];
            bool isLandfill = (f.type == "Landfill");
            if ((pass == 0 && isLandfill) || (pass == 1 && !isLandfill)) continue;  // skip facilities not meant for this pass
            if (!f.supports[c.category]) continue;

            double freeCap = f.capacity - f.currentLoad;
            if (verbose) {
                cout << "  " << YELLOW << f.id << RESET << " " << left << setw(26) << fit(f.name, 25)
                     << " load " << fixed << setprecision(1) << f.currentLoad << "/" << f.capacity;
            }
            if (c.quantity <= freeCap) {
                if (verbose) cout << GREEN << "  -> OK" << RESET << "\n";
                chosen = i;  // first fit wins; break stops checking the rest
                break;
            }
            if (verbose) cout << RED << "  -> " << f.currentLoad << " + " << c.quantity << " = "
                              << f.currentLoad + c.quantity << " > " << f.capacity << ", REJECTED" << RESET << "\n";
        }
        if (verbose && pass == 0 && chosen == -1) printInfo("No recycling option fits, checking landfills...");
    }

    if (chosen == -1) {
        if (verbose) printError("No compatible facility has " + toStr(c.quantity) + " t free. Collection " +
                                toStr(c.id) + " stays unallocated.");
        return -1;
    }

    Facility& f = facilities[chosen];
    f.currentLoad += c.quantity;
    c.allocatedFacilityId = f.id;
    appendAllocation(c.id, f.id, (int)c.category, c.quantity);  // record it in allocations.txt as history
    if (verbose) {
        printOK(toStr(c.quantity) + " t allocated to facility " + toStr(f.id) + " (" + f.name + "). New load: " +
                toStr(f.currentLoad) + "/" + toStr(f.capacity));
        if (f.type == "Landfill") printWarn("Sent to a landfill: this waste will not be recycled.");
    }
    return chosen;
}

// Allocates one collection chosen by ID, and saves both files only if it worked.
static void allocateOne() {
    printTitle("Allocate a Collection");
    int ci = findCollectionById(readInt("Collection ID to allocate: "));
    if (ci == -1) { printError("Collection not found."); return; }
    if (allocateCollection(ci, true) != -1) {
        saveCollections();
        saveFacilities();
    }
}

// Tries to allocate every completed, unallocated collection in one go and reports each result.
static void allocateAll() {
    printTitle("Auto-allocate All Completed Collections");
    int done = 0, failed = 0;
    for (int i = 0; i < collectionCount; i++) {
        if (!collections[i].completed || collections[i].allocatedFacilityId != -1) continue;
        int fi = allocateCollection(i, false);
        if (fi != -1) {
            done++;
            cout << GREEN << "  [OK] " << RESET << "Collection " << collections[i].id << " -> facility "
                 << facilities[fi].id << " (" << facilities[fi].name << ")\n";
        } else {
            failed++;
            cout << RED << "  [--] " << RESET << "Collection " << collections[i].id
                 << ": no compatible facility with enough free capacity\n";
        }
    }
    if (done + failed == 0) { printInfo("No completed, unallocated collections."); return; }
    saveCollections();
    saveFacilities();
    printOK(toStr(done) + " allocated, " + toStr(failed) + " could not be allocated.");
}

// Lists the facilities that accept a chosen category, so options can be checked before allocating.
static void showCompatible() {
    printTitle("Compatible Facilities for a Category");
    int cat = readCategory();
    int found = 0;
    for (int i = 0; i < facilityCount; i++) {
        if (!facilities[i].supports[cat]) continue;
        if (found == 0) printFacilityHeader();
        printFacilityRow(facilities[i]);
        found++;
    }
    if (found == 0) printWarn("No facility accepts " + categoryName(cat) + ".");
}

// Reads allocations.txt straight from disk and prints it as a table. It is a history log,
// so it is never loaded into an array.
static void viewAllocationLog() {
    printTitle("Allocation History");
    ifstream in(ALLOCATION_FILE.c_str());  // ifstream opens a file for reading; c_str() gives the char* form it needs
    if (!in.is_open()) { printInfo("No allocations yet."); return; }
    string line, f[10];
    int rows = 0;
    double total = 0;
    while (getline(in, line)) {
        if (trim(line).empty()) continue;
        try {
            if (splitCSV(line, f, 10) != 4) throw invalid_argument("fields");  // jumps to the catch below, which skips this line
            int cat = toInt(f[2]);
            double qty = toDouble(f[3]);
            if (rows == 0) {
                cout << BOLD << WHITE << left << setw(13) << "Collection" << setw(11) << "Facility"
                     << setw(10) << "Category" << right << setw(10) << "Tons" << RESET << "\n";
                printLine(44);
            }
            cout << YELLOW << left << setw(13) << f[0] << RESET << CYAN << setw(11) << f[1] << RESET
                 << categoryColor(cat) << setw(10) << categoryName(cat) << RESET
                 << right << setw(10) << fixed << setprecision(1) << qty << "\n";
            rows++;
            total += qty;
        } catch (invalid_argument&) {
            printWarn("Skipped a bad line in " + ALLOCATION_FILE);
        }
    }
    if (rows == 0) printInfo("No allocations yet.");
    else printOK(toStr(rows) + " allocation(s), " + toStr(total) + " tons in total.");
}

// Menu loop for resource allocation.
void allocationMenu() {
    int choice;
    do {
        printTitle("RESOURCE ALLOCATION");
        cout << YELLOW << "  1" << RESET << ". Allocate one collection\n"
             << YELLOW << "  2" << RESET << ". Auto-allocate all completed collections\n"
             << YELLOW << "  3" << RESET << ". Show compatible facilities for a category\n"
             << YELLOW << "  4" << RESET << ". View allocation history\n"
             << YELLOW << "  0" << RESET << ". Back\n";
        choice = readIntRange("Enter choice: ", 0, 4);
        switch (choice) {
            case 1: allocateOne(); break;
            case 2: allocateAll(); break;
            case 3: showCompatible(); break;
            case 4: viewAllocationLog(); break;
        }
    } while (choice != 0);
}
