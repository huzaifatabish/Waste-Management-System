// collection.cpp - waste collection across cities and zones: teams, quantities, status.
#include <iostream>
#include <iomanip>
#include "common.h"
#include "colors.h"
#include "utils.h"
#include "storage.h"
#include "collection.h"
#include "waste.h"

// Returns the array index of the collection with this ID, or -1 if there is none.
int findCollectionById(int id) {
    for (int i = 0; i < collectionCount; i++) {
        if (collections[i].id == id) return i;
    }
    return -1;
}

// Highest existing collection ID + 1, shown to the user as a suggested free ID.
static int nextCollectionId() {
    int maxId = 0;
    for (int i = 0; i < collectionCount; i++) {
        if (collections[i].id > maxId) maxId = collections[i].id;
    }
    return maxId + 1;
}

// Column titles for collection tables, shared by every list and search screen.
void printCollectionHeader() {
    cout << BOLD << WHITE << left << setw(6) << "ID" << setw(16) << "City" << setw(14) << "Zone"
         << setw(10) << "Category" << right << setw(10) << "Tons" << "  " << left << setw(8) << "Team"
         << setw(11) << "Status" << "Facility" << RESET << "\n";
    printLine(83);
}

// Prints one collection as a row, with the status colored (yellow pending, green completed).
void printCollectionRow(const CollectionRecord& c) {
    cout << YELLOW << left << setw(6) << c.id << RESET
         << setw(16) << fit(c.city, 15) << setw(14) << fit(c.zone, 13)
         << categoryColor(c.category) << setw(10) << categoryName(c.category) << RESET
         << right << setw(10) << fixed << setprecision(1) << c.quantity << "  "
         << left << setw(8) << fit(c.team, 7)
         << (c.completed ? GREEN : YELLOW) << setw(11) << (c.completed ? "COMPLETED" : "PENDING") << RESET;  // ternary ?: picks the color and the text in one go
    if (c.allocatedFacilityId == -1) cout << GRAY << "-" << RESET;  // -1 = not sent to any facility yet
    else cout << CYAN << c.allocatedFacilityId << RESET;
    cout << "\n";
}

// Checks there is still room, because the array has a fixed size (MAX_COLLECTIONS).
static bool canAddCollection() {
    if (collectionCount >= MAX_COLLECTIONS) {
        printError("Storage full (" + toStr(MAX_COLLECTIONS) + " collections).");
        return false;
    }
    return true;
}

// Asks for an ID until it is positive and not already used, so IDs stay unique.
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

// Adds a collection typed in by hand. Every new collection starts PENDING and unallocated.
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

// Creates a collection from an existing waste record, copying its city, zone and category.
// The quantity can't exceed the record's, since you can't collect more than exists.
static void addCollectionFromWaste() {
    printTitle("Create Collection from Waste Record");
    if (!canAddCollection()) return;
    int wi = findWasteById(readInt("Waste record ID: "));
    if (wi == -1) { printError("Waste record not found."); return; }
    const WasteRecord& w = wastes[wi];  // const reference: read the record without copying or changing it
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

// Returns a pointer to the first pending collection in collections[], or nullptr if there is none.
CollectionRecord* findFirstPending() {
    for (CollectionRecord* p = collections; p < collections + collectionCount; p++) {
        if (!p->completed) return p;
    }
    return nullptr;
}

// Shows the first pending collection and, if the user agrees, marks it completed through the pointer.
static void completeNextPending() {
    printTitle("Complete Next Pending Collection");
    CollectionRecord* p = findFirstPending();
    if (p == nullptr) { printInfo("No pending collections."); return; }   // always check for nullptr
    printCollectionHeader();
    printCollectionRow(*p);
    if (!readYesNo("Mark this collection completed?")) { printInfo("No changes made."); return; }
    p->completed = true;
    saveCollections();
    printOK("Collection " + toStr(p->id) + " marked COMPLETED.");
}

// Marks a pending collection as completed. This is required before it can be allocated.
static void markCompleted() {
    printTitle("Mark Collection Completed");
    int idx = findCollectionById(readInt("Collection ID: "));
    if (idx == -1) { printError("Collection not found."); return; }
    if (collections[idx].completed) { printInfo("Collection is already COMPLETED."); return; }
    collections[idx].completed = true;
    saveCollections();
    printOK("Collection " + toStr(collections[idx].id) + " marked " + GREEN + "COMPLETED" + RESET + ".");
}

// Changes the team of a pending collection. Blocked once completed, so the history stays correct.
static void assignTeam() {
    printTitle("Assign / Change Team");
    int idx = findCollectionById(readInt("Collection ID: "));
    if (idx == -1) { printError("Collection not found."); return; }
    CollectionRecord& c = collections[idx];  // reference: changing c changes the array element itself
    if (c.completed) { printError("Collection is already completed; its team cannot change."); return; }
    cout << "Current team: " << CYAN << c.team << RESET << "\n";
    c.team = readLine("New team: ");
    saveCollections();
    printOK("Team " + c.team + " assigned to collection " + toStr(c.id) + ".");
}

// Deletes a collection that has not been allocated yet. Allocated collections are blocked,
// because their tons are already part of a facility's load and listed in allocations.txt.
static void deleteCollection() {
    printTitle("Delete Collection");
    if (collectionCount == 0) { printInfo("No collections yet."); return; }

    int id = readInt("Collection ID: ");
    int idx = findCollectionById(id);
    if (idx == -1) { printError("Collection " + toStr(id) + " not found."); return; }

    const CollectionRecord& c = collections[idx];
    printCollectionHeader();
    printCollectionRow(c);

    if (c.allocatedFacilityId != -1) {
        printError("Cannot delete: collection is allocated to facility " + toStr(c.allocatedFacilityId) +
                   " and its waste is part of that facility's load.");
        return;
    }
    if (!readYesNo(RED + "Delete collection " + toStr(id) + "?" + RESET)) {
        printInfo("Deletion cancelled.");
        return;
    }

    for (int i = idx; i < collectionCount - 1; i++) {  // close the gap in the array
        collections[i] = collections[i + 1];
    }
    collectionCount--;

    if (saveCollections()) printOK("Collection " + toStr(id) + " deleted.");
    else printError("Collection removed from memory, but saving collection_records.txt failed.");
}

// Finds collections by city and, optionally, zone (leave zone empty to match all zones).
static void searchCollections() {
    printTitle("Search Collections");
    string city = readLine("City (or part of it): ");
    string zone = readLine("Zone (Enter for all zones): ", true);  // true = empty input is allowed here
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

// Lists all, only pending or only completed collections, so one function serves three menu options.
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

// Menu loop for collection management; 0 goes back to the main menu.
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
             << RED    << "  9" << RESET << ". Delete collection\n"
             << YELLOW << " 10" << RESET << ". Complete next pending collection\n"
             << YELLOW << "  0" << RESET << ". Back\n";
        choice = readIntRange("Enter choice: ", 0, 10);
        switch (choice) {
            case 1: addCollection(); break;
            case 2: addCollectionFromWaste(); break;
            case 3: markCompleted(); break;
            case 4: assignTeam(); break;
            case 5: searchCollections(); break;
            case 6: viewCollections(0); break;
            case 7: viewCollections(1); break;
            case 8: viewCollections(2); break;
            case 9: deleteCollection(); break;
            case 10: completeNextPending(); break;
        }
    } while (choice != 0);
}
