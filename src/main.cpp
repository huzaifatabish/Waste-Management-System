// main.cpp - Urban Waste Collection & Recycling Management System
// Loads all records, shows the main menu, and saves everything on exit.
#include <iostream>
#include "common.h"
#include "colors.h"
#include "utils.h"
#include "storage.h"
#include "dataset.h"
#include "waste.h"
#include "collection.h"
#include "facility.h"
#include "allocation.h"
#include "recycling.h"
#include "reports.h"

// Prints the title banner once at startup so it's clear which program is running.
static void printBanner() {  // static: this function is only visible inside this file
    cout << GREEN << BOLD
         << "\n  ==============================================================\n"
         << "     URBAN WASTE COLLECTION & RECYCLING MANAGEMENT SYSTEM\n"
         << "  ==============================================================\n" << RESET
         << GRAY << "     Data: World Bank, What a Waste 3.0 (CC BY 4.0)\n" << RESET;
}

// Shows a one-line count of every record type above the main menu,
// so the user can see what is loaded without opening each module.
static void printStatusBar() {
    int pending = 0;
    for (CollectionRecord* p = collections; p < collections + collectionCount; p++) {  // moving pointer
        if (!p->completed) pending++;  // -> reads the completed field of the record p points to
    }
    cout << GRAY << "  Records: " << RESET
         << CYAN << wasteCount << RESET << " waste | "
         << CYAN << collectionCount << RESET << " collections (" << YELLOW << pending << " pending" << RESET << ") | "
         << CYAN << facilityCount << RESET << " facilities | "
         << CYAN << batchCount << RESET << " batches\n";
}

// Entry point: loads all record files, loops on the main menu until Exit is chosen,
// then saves everything so no change is lost.
int main() {
    enableColors();  // must run first, or Windows prints the color codes as raw text
    printBanner();
    loadAll();

    int choice;
    do {  // do-while, because the menu has to show at least once
        printTitle("===== WASTE MANAGEMENT SYSTEM =====");
        printStatusBar();
        cout << YELLOW << "  1" << RESET << ". Dataset Management\n"
             << YELLOW << "  2" << RESET << ". Waste Classification\n"
             << YELLOW << "  3" << RESET << ". Collection Management\n"
             << YELLOW << "  4" << RESET << ". Facility Management\n"
             << YELLOW << "  5" << RESET << ". Resource Allocation\n"
             << YELLOW << "  6" << RESET << ". Recycling Operations\n"
             << YELLOW << "  7" << RESET << ". Reports and Analytics\n"
             << RED    << "  8" << RESET << ". Exit\n";
        choice = readIntRange("Enter your choice: ", 1, 8);

        switch (choice) {
            case 1: datasetMenu(); break;
            case 2: wasteMenu(); break;
            case 3: collectionMenu(); break;
            case 4: facilityMenu(); break;
            case 5: allocationMenu(); break;
            case 6: recyclingMenu(); break;
            case 7: reportsMenu(); break;
            case 8:
                if (saveAll()) printInfo("All records saved. Goodbye!");
                else printWarn("Some records could not be saved (see errors above).");
                break;
        }
    } while (choice != 8);

    return 0;
}
