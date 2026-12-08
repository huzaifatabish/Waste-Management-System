// dataset.cpp - imports and browses the World Bank "What a Waste 3.0" CSV files.
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include "common.h"
#include "colors.h"
#include "utils.h"
#include "storage.h"
#include "dataset.h"
#include "waste.h"

const int DS_FIELDS = 20;  // max columns read from one CSV line

// Imports waste_generation.csv into the waste records, added to or replacing the current ones.
// Bad rows are counted and skipped, so one broken line doesn't stop the whole import.
void importWasteGeneration() {
    printTitle("Import " + WASTE_DATASET);
    ifstream in(WASTE_DATASET.c_str());  // open the CSV for reading
    if (!in.is_open()) {
        printError("Cannot open " + WASTE_DATASET + " (is_open() failed). Check the file exists "
                   "and run the program from the project folder.");
        return;
    }

    if (wasteCount > 0) {
        cout << YELLOW << "There are already " << wasteCount << " waste records.\n" << RESET
             << "  1-Append dataset to them   2-Replace all records   0-Cancel\n";
        int choice = readIntRange("Choice: ", 0, 2);
        if (choice == 0) { printInfo("Import cancelled."); return; }
        if (choice == 2) wasteCount = 0;  // replace: resetting the count lets new rows overwrite the old ones
    }

    string line, f[DS_FIELDS];
    int imported = 0, bad = 0, noSpace = 0, headers = 0;
    int nextId = nextWasteId();

    if (getline(in, line)) headers = 1;             // skip the header row

    while (getline(in, line)) {
        if (trim(line).empty()) continue;
        if (wasteCount >= MAX_WASTE) { noSpace++; continue; }
        try {
            if (splitCSV(line, f, DS_FIELDS) != 4) throw invalid_argument("expected 4 columns");
            int cat = parseCategory(f[2]);
            if (cat < 0) throw invalid_argument("unknown category");
            double qty = toDouble(f[3]);             // throws on blank/invalid text
            if (qty < 0) throw invalid_argument("negative quantity");

            WasteRecord w;
            w.id = nextId++;
            w.city = f[0];
            w.zone = f[1];                           // dataset has no zones: country is used
            w.category = (Category)cat;
            w.quantity = qty;
            wastes[wasteCount++] = w;
            imported++;
        } catch (invalid_argument&) {
            bad++;
        }
    }
    saveWastes();
    printOK("Imported " + toStr(imported) + " records (" + toStr(headers) + " header skipped, " +
            toStr(bad) + " bad lines).");
    if (noSpace > 0) printWarn(toStr(noSpace) + " rows not imported: storage limit MAX_WASTE reached.");
}

// Reads waste_composition.csv on demand and shows a city's waste mix as colored bars.
// Blank cells show as "not reported" instead of being counted as 0.
static void viewCityComposition() {
    printTitle("City Waste Composition");
    ifstream in(COMPOSITION_DATASET.c_str());
    if (!in.is_open()) { printError("Cannot open " + COMPOSITION_DATASET); return; }

    string search = readLine("City name (or part of it): ");
    string line, f[DS_FIELDS];
    getline(in, line);                               // header
    // columns: city,country,region,population,total_tons_per_year,year,plastic,paper,glass,metal,organic,ewaste
    int found = 0;
    while (getline(in, line)) {
        int n = splitCSV(line, f, DS_FIELDS);
        if (n < 12 || !containsIgnoreCase(f[0], search))
         continue;
         //Ignore case checks the availability of desired entity while ignoring its order.
         //string::npos indicates that string was not found
        found++;
        cout << "\n" << BOLD << WHITE << f[0] << ", " << f[1] << RESET << GRAY << "  (" << f[2] << ")" << RESET << "\n";
        cout << "  Population: " << YELLOW << (f[3].empty() ? "n/a" : f[3]) << RESET
             << "   Waste: " << YELLOW << f[4] << RESET << " tons/year (" << f[5] << ")\n";
        double known = 0;
        for (int c = 0; c < 6; c++) {                // the 6 dataset categories
            cout << "  " << categoryColor(c) << left << setw(9) << categoryName(c) << RESET;
            if (f[6 + c].empty()) {
                cout << GRAY << "  not reported" << RESET << "\n";
                continue;
            }
            try {
                double pct = toDouble(f[6 + c]);
                known += pct;
                cout << categoryColor(c) << bar(pct, 30) << RESET << " " << right << setw(6)
                     << fixed << setprecision(2) << pct << " %\n";
            } catch (invalid_argument&) {
                cout << RED << "  bad value" << RESET << "\n";
            }
        }
        cout << GRAY << "  Other / unlisted: " << fixed << setprecision(2) << (100 - known) << " %" << RESET << "\n";
    }
    if (found == 0) printWarn("No city matching '" + search + "' in the dataset.");
    else printOK(toStr(found) + " city record(s) shown.");
}

// Shows how a country handles its waste (recycling, landfill, open dumps...) from recycling_statistics.csv.
static void viewCountryRecycling() {
    printTitle("Country Recycling Statistics");
    ifstream in(RECYCLING_DATASET.c_str());
    if (!in.is_open()) { printError("Cannot open " + RECYCLING_DATASET); return; }

    string search = readLine("Country name (or part of it): ");
    string line, f[DS_FIELDS];
    getline(in, line);
    const string labels[7] = { "Recycling", "Composting", "Incineration", "Sanitary landfill",
                               "Controlled landfill", "Open dump", "Collection coverage" };
    const string colors[7] = { GREEN, GREEN, YELLOW, BLUE, BLUE, RED, CYAN };
    int found = 0;
    while (getline(in, line)) {
        int n = splitCSV(line, f, DS_FIELDS);
        if (n < 11 || !containsIgnoreCase(f[0], search)) continue;
        found++;
        cout << "\n" << BOLD << WHITE << f[0] << RESET << GRAY << "  (" << f[1] << ")" << RESET << "\n";
        cout << "  Municipal solid waste: " << YELLOW << f[2] << RESET << " tons/year (" << f[3] << ")\n";
        for (int i = 0; i < 7; i++) {
            cout << "  " << left << setw(20) << labels[i];
            if (f[4 + i].empty()) { cout << GRAY << "not reported" << RESET << "\n"; continue; }
            try {
                double pct = toDouble(f[4 + i]);
                cout << colors[i] << bar(pct, 25) << RESET << " " << right << setw(6)
                     << fixed << setprecision(2) << pct << " %\n";
            } catch (invalid_argument&) {
                cout << RED << "bad value" << RESET << "\n";
            }
        }
    }
    if (found == 0) printWarn("No country matching '" + search + "' in the dataset.");
}

// Counts the data rows in a CSV file (header excluded), or returns -1 if the file is missing.
static int countDataRows(const string& path) {
    ifstream in(path.c_str());
    if (!in.is_open()) return -1;
    string line;
    int rows = -1;                                   // -1 so the header is not counted
    while (getline(in, line)) {
        if (!trim(line).empty()) rows++;
    }
    return rows < 0 ? 0 : rows;
}

// Lists each dataset file with its row count (or MISSING), so setup problems are easy to spot.
static void datasetSummary() {
    printTitle("Dataset Files");
    const string files[3] = { WASTE_DATASET, COMPOSITION_DATASET, RECYCLING_DATASET };
    for (int i = 0; i < 3; i++) {
        int rows = countDataRows(files[i]);
        cout << "  " << left << setw(36) << files[i];
        if (rows < 0) cout << RED << "MISSING" << RESET << "\n";
        else cout << GREEN << rows << " rows" << RESET << "\n";
    }
    cout << GRAY << "  Source: World Bank, What a Waste 3.0 Global Database (CC BY 4.0)" << RESET << "\n";
}

// Empties waste_records.txt after confirmation. The CSV files are never touched, so the
// data can be imported again.
static void clearWasteRecords() {
    printTitle("Clear Waste Records");
    if (wasteCount == 0) { printInfo("records/waste_records.txt is already empty."); return; }
    cout << YELLOW << "This deletes all " << wasteCount << " records from " << WASTE_FILE << ".\n"
         << "The CSV files in datasets/ are NOT changed, so you can import them again later.\n" << RESET;
    if (!readYesNo(RED + "Clear all waste records?" + RESET)) { printInfo("Nothing cleared."); return; }
    int removed = wasteCount;
    wasteCount = 0;
    if (saveWastes()) printOK("Cleared " + toStr(removed) + " waste records. Dataset CSV files untouched.");
}

// Menu loop for dataset management.
void datasetMenu() {
    int choice;
    do {
        printTitle("DATASET MANAGEMENT");
        cout << YELLOW << "  1" << RESET << ". Import waste_generation.csv\n"
             << YELLOW << "  2" << RESET << ". View imported waste records\n"
             << YELLOW << "  3" << RESET << ". City waste composition (dataset)\n"
             << YELLOW << "  4" << RESET << ". Country recycling statistics (dataset)\n"
             << YELLOW << "  5" << RESET << ". Dataset file summary\n"
             << YELLOW << "  6" << RESET << ". Clear waste records (.txt only, CSV kept)\n"
             << YELLOW << "  0" << RESET << ". Back\n";
        choice = readIntRange("Enter choice: ", 0, 6);
        switch (choice) {
            case 1: importWasteGeneration(); break;
            case 2: viewAllWaste(); break;
            case 3: viewCityComposition(); break;
            case 4: viewCountryRecycling(); break;
            case 5: datasetSummary(); break;
            case 6: clearWasteRecords(); break;
        }
    } while (choice != 0);
}
