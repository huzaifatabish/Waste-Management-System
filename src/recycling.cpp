// recycling.cpp - recycling batches: received, processed and recovered quantities.
// Processing a batch frees capacity at the facility (currentLoad -= processed).
#include <iostream>
#include <iomanip>
#include "common.h"
#include "colors.h"
#include "utils.h"
#include "storage.h"
#include "recycling.h"
#include "facility.h"

// Returns the array index of the batch with this ID, or -1 if not found.
int findBatchById(int id) {
    for (int i = 0; i < batchCount; i++) {
        if (batches[i].batchId == id) return i;
    }
    return -1;
}

// Share of processed waste that was actually recovered: recovered / processed x 100.
// b = const pointer to the batch (read only).
double recoveryRate(const RecyclingBatch* b) {
    if (b->processed == 0) return 0;                 // avoid division by zero
    return b->recovered / b->processed * 100.0;
}

// Column titles for batch tables.
static void printBatchHeader() {
    cout << BOLD << WHITE << left << setw(7) << "Batch" << setw(10) << "Facility" << setw(10) << "Category"
         << right << setw(11) << "Received" << setw(11) << "Processed" << setw(11) << "Recovered"
         << setw(11) << "Remaining" << setw(10) << "Rate" << RESET << "\n";
    printLine(81);
}

// Green for a good recovery rate (70%+), yellow for average, red for poor.
static string rateColor(double rate) {
    if (rate >= 70) return GREEN;
    if (rate >= 40) return YELLOW;
    return RED;
}

// Prints one batch as a row. Remaining (received - processed) is calculated here, not stored.
static void printBatchRow(const RecyclingBatch& b) {
    double rate = recoveryRate(&b);
    cout << YELLOW << left << setw(7) << b.batchId << RESET << CYAN << setw(10) << b.facilityId << RESET
         << categoryColor(b.category) << setw(10) << categoryName(b.category) << RESET
         << right << fixed << setprecision(1)
         << setw(11) << b.received << setw(11) << b.processed << setw(11) << b.recovered
         << setw(11) << (b.received - b.processed)
         << rateColor(rate) << setw(8) << setprecision(2) << rate << " %" << RESET << "\n";
}

// Records a batch, enforcing recovered <= processed <= received <= facility load,
// then lowers the facility's load because processed waste has left it.
static void addBatch() {
    printTitle("Record Recycling Batch");
    if (batchCount >= MAX_BATCHES) { printError("Storage full."); return; }

    RecyclingBatch b;
    b.batchId = readInt("Batch ID: ");
    while (b.batchId <= 0 || findBatchById(b.batchId) != -1) {
        if (b.batchId <= 0) printError("ID must be positive.");
        else printError("Batch " + toStr(b.batchId) + " already exists.");
        b.batchId = readInt("Enter a different batch ID: ");
    }

    int fi = findFacilityById(readInt("Facility ID: "));
    if (fi == -1) { printError("Facility not found."); return; }
    Facility& f = facilities[fi];
    b.facilityId = f.id;
    if (f.currentLoad <= 0) {
        printError("Facility " + toStr(f.id) + " has no waste waiting (load 0). Allocate collections to it first.");
        return;
    }
    cout << "Facility " << CYAN << f.name << RESET << " has " << YELLOW << fixed << setprecision(1)
         << f.currentLoad << " t" << RESET << " waiting.\n";

    b.category = readCategory();
    if (!f.supports[b.category]) {
        printError(f.name + " does not accept " + categoryName(b.category) + ".");
        return;
    }

    b.received = readPositiveDouble("Received (tons): ");
    while (b.received > f.currentLoad) {
        printError("Cannot receive more than the facility's load (" + toStr(f.currentLoad) + " t).");
        b.received = readPositiveDouble("Received (tons): ");
    }
    b.processed = readNonNegativeDouble("Processed (tons): ");
    while (b.processed > b.received) {
        printError("Processed cannot exceed received (" + toStr(b.received) + ").");
        b.processed = readNonNegativeDouble("Processed (tons): ");
    }
    b.recovered = readNonNegativeDouble("Recovered (tons): ");
    while (b.recovered > b.processed) {
        printError("Recovered cannot exceed processed (" + toStr(b.processed) + ").");
        b.recovered = readNonNegativeDouble("Recovered (tons): ");
    }

    batches[batchCount++] = b;
    f.currentLoad -= b.processed;                    // processed waste leaves the facility
    if (f.currentLoad < 0) f.currentLoad = 0;  // safety: decimal rounding must never leave a negative load
    saveBatches();
    saveFacilities();

    double rate = recoveryRate(&b);
    printOK("Batch " + toStr(b.batchId) + " saved.");
    cout << "     Remaining:     " << fixed << setprecision(1) << (b.received - b.processed) << " t   ("
         << b.received << " - " << b.processed << ")\n";
    cout << "     Recovery rate: " << rateColor(rate) << setprecision(2) << rate << " %" << RESET
         << " (" << setprecision(1) << b.recovered << " / " << b.processed << " x 100)\n";
    cout << "     Facility load: " << f.currentLoad << " / " << f.capacity << " t\n";
}

// Lists all batches, or one facility's (-1 means all), with totals and the overall rate.
static void viewBatches(int facilityId) {           // facilityId = -1 means all
    printTitle(facilityId == -1 ? "All Recycling Batches" : "Batches of Facility " + toStr(facilityId));
    int shown = 0;
    double rec = 0, proc = 0, recov = 0;
    for (int i = 0; i < batchCount; i++) {
        if (facilityId != -1 && batches[i].facilityId != facilityId) continue;
        if (shown == 0) printBatchHeader();
        printBatchRow(batches[i]);
        rec += batches[i].received;
        proc += batches[i].processed;
        recov += batches[i].recovered;
        shown++;
    }
    if (shown == 0) { printInfo("No batches to show."); return; }
    printLine(81);
    double rate = (proc > 0) ? recov / proc * 100 : 0;
    cout << BOLD << left << setw(27) << "TOTAL" << RESET << right << fixed << setprecision(1)
         << setw(11) << rec << setw(11) << proc << setw(11) << recov << setw(11) << (rec - proc)
         << rateColor(rate) << setw(8) << setprecision(2) << rate << " %" << RESET << "\n";
}

// Menu loop for recycling operations.
void recyclingMenu() {
    int choice;
    do {
        printTitle("RECYCLING OPERATIONS");
        cout << YELLOW << "  1" << RESET << ". Record a recycling batch\n"
             << YELLOW << "  2" << RESET << ". View all batches\n"
             << YELLOW << "  3" << RESET << ". View batches of one facility\n"
             << YELLOW << "  0" << RESET << ". Back\n";
        choice = readIntRange("Enter choice: ", 0, 3);
        switch (choice) {
            case 1: addBatch(); break;
            case 2: viewBatches(-1); break;
            case 3: viewBatches(readInt("Facility ID: ")); break;
        }
    } while (choice != 0);
}
