// collection.cpp - waste collection across cities and zones: teams, quantities, status.
#include <iostream>
#include <iomanip>
#include "common.h"
#include "colors.h"
#include "utils.h"
#include "storage.h"
#include "collection.h"
#include "waste.h"

int findCollectionById(int id) {
    for (int i = 0; i < collectionCount; i++) {
        if (collections[i].id == id) return i;
    }
    return -1;
}

static int nextCollectionId() {
    int maxId = 0;
    for (int i = 0; i < collectionCount; i++) {
        if (collections[i].id > maxId) maxId = collections[i].id;
    }
    return maxId + 1;
}

void printCollectionHeader() {
    cout << BOLD << WHITE << left << setw(6) << "ID" << setw(16) << "City" << setw(14) << "Zone"
         << setw(10) << "Category" << right << setw(10) << "Tons" << "  " << left << setw(8) << "Team"
         << setw(11) << "Status" << "Facility" << RESET << "\n";
    printLine(83);
}

void printCollectionRow(const CollectionRecord& c) {
    cout << YELLOW << left << setw(6) << c.id << RESET
         << setw(16) << fit(c.city, 15) << setw(14) << fit(c.zone, 13)
         << categoryColor(c.category) << setw(10) << categoryName(c.category) << RESET
         << right << setw(10) << fixed << setprecision(1) << c.quantity << "  "
         << left << setw(8) << fit(c.team, 7)
         << (c.completed ? GREEN : YELLOW) << setw(11) << (c.completed ? "COMPLETED" : "PENDING") << RESET;
    if (c.allocatedFacilityId == -1) cout << GRAY << "-" << RESET;
    else cout << CYAN << c.allocatedFacilityId << RESET;
    cout << "\n";
}

static bool canAddCollection() {
    if (collectionCount >= MAX_COLLECTIONS) {
        printError("Storage full (" + toStr(MAX_COLLECTIONS) + " collections).");
        return false;
    }
    return true;
}

static int readNewCollectionId() {
    cout << GRAY << "Suggested free ID: " << nextCollectionId() << RESET << "\n";
    int id = readInt("Collection ID: ");
    while (id <= 0 || findCollectionById(id) != -1) {
        if (id <= 0) printError("ID must be positive.");
        else printError("ID " + toStr(id) + " already exists.");
        id = readInt("Enter a different ID: ");
    }
    return id;
}

static void addCollection() {
    printTitle("Add Collection");
    if (!canAddCollection()) return;
    CollectionRecord c;
    c.id = readNewCollectionId();
    c.city = readLine("City: ");
    c.zone = readLine("Zone: ");
    c.category = readCategory();
    c.quantity = readPositiveDouble("Quantity collected (tons): ");
    c.team = readLine("Team (e.g. T-03): ");
    c.completed = false;
    c.allocatedFacilityId = -1;
    collections[collectionCount++] = c;
    saveCollections();
    printOK("Collection " + toStr(c.id) + " added. Status: " + YELLOW + "PENDING" + RESET);
}

// Creates a collection that picks up (part of) an existing waste record.
static void addCollectionFromWaste() {
    printTitle("Create Collection from Waste Record");
    if (!canAddCollection()) return;
    int wi = findWasteById(readInt("Waste record ID: "));
    if (wi == -1) { printError("Waste record not found."); return; }
    const WasteRecord& w = wastes[wi];
    printWasteHeader();
    printWasteRow(w);

    CollectionRecord c;
    c.id = readNewCollectionId();
    c.city = w.city;
    c.zone = w.zone;
    c.category = w.category;
    c.quantity = readPositiveDouble("Quantity to collect (tons): ");
    while (c.quantity > w.quantity) {
        printError("Cannot collect more than the record's " + toStr(w.quantity) + " tons.");
        c.quantity = readPositiveDouble("Quantity to collect (tons): ");
    }
    c.team = readLine("Team (e.g. T-03): ");
    c.completed = false;
    c.allocatedFacilityId = -1;
    collections[collectionCount++] = c;
    saveCollections();
    printOK("Collection " + toStr(c.id) + " created for " + w.city + ". Status: " + YELLOW + "PENDING" + RESET);
}

static void markCompleted() {
    printTitle("Mark Collection Completed");
    int idx = findCollectionById(readInt("Collection ID: "));
    if (idx == -1) { printError("Collection not found."); return; }
    if (collections[idx].completed) { printInfo("Collection is already COMPLETED."); return; }
    collections[idx].completed = true;
    saveCollections();
    printOK("Collection " + toStr(collections[idx].id) + " marked " + GREEN + "COMPLETED" + RESET + ".");
}

static void assignTeam() {
    printTitle("Assign / Change Team");
    int idx = findCollectionById(readInt("Collection ID: "));
    if (idx == -1) { printError("Collection not found."); return; }
    CollectionRecord& c = collections[idx];
    if (c.completed) { printError("Collection is already completed; its team cannot change."); return; }
    cout << "Current team: " << CYAN << c.team << RESET << "\n";
    c.team = readLine("New team: ");
    saveCollections();
    printOK("Team " + c.team + " assigned to collection " + toStr(c.id) + ".");
}

static void searchCollections() {
    printTitle("Search Collections");
    string city = readLine("City (or part of it): ");
    string zone = readLine("Zone (Enter for all zones): ", true);
    int found = 0;
    double total = 0;
    for (int i = 0; i < collectionCount; i++) {
        const CollectionRecord& c = collections[i];
        if (containsIgnoreCase(c.city, city) && (zone.empty() || containsIgnoreCase(c.zone, zone))) {
            if (found == 0) printCollectionHeader();
            printCollectionRow(c);
            found++;
            total += c.quantity;
        }
    }
    if (found == 0) printWarn("No collections found.");
    else printOK(toStr(found) + " collection(s), " + toStr(total) + " tons.");
}

static void viewCollections(int filter) {   // 0 = all, 1 = pending, 2 = completed
    const string names[3] = { "All Collections", "Pending Collections", "Completed Collections" };
    printTitle(names[filter]);
    int shown = 0;
    for (int i = 0; i < collectionCount; i++) {
        const CollectionRecord& c = collections[i];
        if (filter == 1 && c.completed) continue;
        if (filter == 2 && !c.completed) continue;
        if (shown == 0) printCollectionHeader();
        printCollectionRow(c);
        shown++;
    }
    if (shown == 0) printInfo("Nothing to show.");
}

void collectionMenu() {
    int choice;
    do {
        printTitle("COLLECTION MANAGEMENT");
        cout << YELLOW << "  1" << RESET << ". Add collection\n"
             << YELLOW << "  2" << RESET << ". Create collection from waste record\n"
             << YELLOW << "  3" << RESET << ". Mark collection completed\n"
             << YELLOW << "  4" << RESET << ". Assign / change team\n"
             << YELLOW << "  5" << RESET << ". Search by city / zone\n"
             << YELLOW << "  6" << RESET << ". View all\n"
             << YELLOW << "  7" << RESET << ". View pending only\n"
             << YELLOW << "  8" << RESET << ". View completed only\n"
             << YELLOW << "  0" << RESET << ". Back\n";
        choice = readIntRange("Enter choice: ", 0, 8);
        switch (choice) {
            case 1: addCollection(); break;
            case 2: addCollectionFromWaste(); break;
            case 3: markCompleted(); break;
            case 4: assignTeam(); break;
            case 5: searchCollections(); break;
            case 6: viewCollections(0); break;
            case 7: viewCollections(1); break;
            case 8: viewCollections(2); break;
        }
    } while (choice != 0);
}
