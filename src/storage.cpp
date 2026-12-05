// storage.cpp - loads every record file at startup and saves them after changes.
// File format: one record per line, fields separated by commas (see README.md).
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include "common.h"
#include "colors.h"
#include "utils.h"
#include "storage.h"

const int MAX_FIELDS = 20;  // more than the widest line needs (facilities have 13 fields)

// ======================= Loading =======================

// Reads waste_records.txt into wastes[]. Badly formatted lines are skipped and counted
// instead of crashing the program.
static void loadWastes() {
    ifstream in(WASTE_FILE.c_str());
    if (!in.is_open()) return;              // first run: file does not exist yet
    string line, f[MAX_FIELDS];
    int bad = 0;
    while (getline(in, line)) {
        if (trim(line).empty()) continue;
        if (wasteCount >= MAX_WASTE) { printWarn("Waste storage full, extra lines ignored."); break; }
        try {
            if (splitCSV(line, f, MAX_FIELDS) != 5)  // a waste line must have exactly 5 fields
             throw invalid_argument("wrong field count");
            WasteRecord w;
            w.id = toInt(f[0]);
            w.city = f[1];
            w.zone = f[2];
            int c = toInt(f[3]);
            if (c < 0 || c >= NUM_CATEGORIES) throw invalid_argument("bad category");
            w.category = (Category)c;  // cast the stored number back into the enum
            w.quantity = toDouble(f[4]);
            wastes[wasteCount++] = w;
        } catch (invalid_argument&) {
            bad++;
        }
    }
    if (bad > 0) printWarn(toStr(bad) + " bad line(s) skipped in " + WASTE_FILE);
}

// Reads collection_records.txt into collections[].
static void loadCollections() {
    ifstream in(COLLECTION_FILE.c_str());
    if (!in.is_open()) return;
    string line, f[MAX_FIELDS];
    int bad = 0;
    while (getline(in, line)) {
        if (trim(line).empty()) continue;
        if (collectionCount >= MAX_COLLECTIONS) break;
        try {
            if (splitCSV(line, f, MAX_FIELDS) != 8) throw invalid_argument("wrong field count");
            CollectionRecord c;
            c.id = toInt(f[0]);
            c.city = f[1];
            c.zone = f[2];
            int cat = toInt(f[3]);
            if (cat < 0 || cat >= NUM_CATEGORIES) throw invalid_argument("bad category");
            c.category = (Category)cat;
            c.quantity = toDouble(f[4]);
            c.team = f[5];
            c.completed = (toInt(f[6]) == 1);  // the file stores 1/0; convert it to true/false
            c.allocatedFacilityId = toInt(f[7]);
            collections[collectionCount++] = c;
        } catch (invalid_argument&) {
            bad++;
        }
    }
    if (bad > 0) printWarn(toStr(bad) + " bad line(s) skipped in " + COLLECTION_FILE);
}

// Reads facilities.txt. The last 7 fields are 1/0 flags for the categories a facility accepts.
static void loadFacilities() {
    ifstream in(FACILITY_FILE.c_str());
    if (!in.is_open()) return;
    string line, f[MAX_FIELDS];
    int bad = 0;
    while (getline(in, line)) {
        if (trim(line).empty()) continue;
        if (facilityCount >= MAX_FACILITIES) break;
        try {
            if (splitCSV(line, f, MAX_FIELDS) != 6 + NUM_CATEGORIES) throw invalid_argument("wrong field count");  // 6 normal fields + 7 category flags
            Facility fac;
            fac.id = toInt(f[0]);
            fac.name = f[1];
            fac.type = f[2];
            fac.city = f[3];
            fac.capacity = toDouble(f[4]);
            fac.currentLoad = toDouble(f[5]);
            for (int c = 0; c < NUM_CATEGORIES; c++) {
                fac.supports[c] = (f[6 + c] == "1");
            }
            facilities[facilityCount++] = fac;
        } catch (invalid_argument&) {
            bad++;
        }
    }
    if (bad > 0) printWarn(toStr(bad) + " bad line(s) skipped in " + FACILITY_FILE);
}

// Reads recycling_records.txt into batches[].
static void loadBatches() {
    ifstream in(RECYCLING_FILE.c_str());
    if (!in.is_open()) return;
    string line, f[MAX_FIELDS];
    int bad = 0;
    while (getline(in, line)) {
        if (trim(line).empty()) continue;
        if (batchCount >= MAX_BATCHES) break;
        try {
            if (splitCSV(line, f, MAX_FIELDS) != 6) throw invalid_argument("wrong field count");
            RecyclingBatch b;
            b.batchId = toInt(f[0]);
            b.facilityId = toInt(f[1]);
            int cat = toInt(f[2]);
            if (cat < 0 || cat >= NUM_CATEGORIES) throw invalid_argument("bad category");
            b.category = (Category)cat;
            b.received = toDouble(f[3]);
            b.processed = toDouble(f[4]);
            b.recovered = toDouble(f[5]);
            batches[batchCount++] = b;
        } catch (invalid_argument&) {
            bad++;
        }
    }
    if (bad > 0) printWarn(toStr(bad) + " bad line(s) skipped in " + RECYCLING_FILE);
}

// Called once at startup: resets every count, then loads all record files into memory.
void loadAll() {
    wasteCount = collectionCount = facilityCount = batchCount = 0;  // chained assignment sets all four to 0
    loadWastes();
    loadCollections();
    loadFacilities();
    loadBatches();
    printInfo("Loaded " + toStr(wasteCount) + " waste, " + toStr(collectionCount) + " collections, " +
              toStr(facilityCount) + " facilities, " + toStr(batchCount) + " batches from records/");
}

// ======================= Saving =======================

// Opens a file for writing with 2-decimal number format. Prints a clear error if it fails,
// which usually means the program was started from the wrong folder.
static bool openForWrite(ofstream& out, const string& path) {
    out.open(path.c_str());  // opening for writing wipes the old content first
    if (!out.is_open()) {
        printError("Cannot write " + path + ". Run the program from the project folder "
                   "(the one that contains records/).");
        return false;
    }
    out << fixed << setprecision(2);  // every number in the files gets exactly 2 decimals
    return true;
}

// Rewrites waste_records.txt from the array, one comma-separated line per record.
bool saveWastes() {
    ofstream out;
    if (!openForWrite(out, WASTE_FILE)) return false;
    for (int i = 0; i < wasteCount; i++) {
        const WasteRecord& w = wastes[i];
        out << w.id << ',' << w.city << ',' << w.zone << ',' << (int)w.category << ',' << w.quantity << '\n';  // enum written as its number
    }
    return true;
}

// Rewrites collection_records.txt; completed is written as 1 or 0.
bool saveCollections() {
    ofstream out;
    if (!openForWrite(out, COLLECTION_FILE)) return false;
    for (int i = 0; i < collectionCount; i++) {
        const CollectionRecord& c = collections[i];
        out << c.id << ',' << c.city << ',' << c.zone << ',' << (int)c.category << ',' << c.quantity << ','
            << c.team << ',' << (c.completed ? 1 : 0) << ',' << c.allocatedFacilityId << '\n';
    }
    return true;
}

// Rewrites facilities.txt, with the 7 accepted-category flags at the end of each line.
bool saveFacilities() {
    ofstream out;
    if (!openForWrite(out, FACILITY_FILE)) return false;
    for (int i = 0; i < facilityCount; i++) {
        const Facility& f = facilities[i];
        out << f.id << ',' << f.name << ',' << f.type << ',' << f.city << ','
            << f.capacity << ',' << f.currentLoad;
        for (int c = 0; c < NUM_CATEGORIES; c++) out << ',' << (f.supports[c] ? 1 : 0);
        out << '\n';
    }
    return true;
}

// Rewrites recycling_records.txt from the batches[] array.
bool saveBatches() {
    ofstream out;
    if (!openForWrite(out, RECYCLING_FILE)) return false;
    for (int i = 0; i < batchCount; i++) {
        const RecyclingBatch& b = batches[i];
        out << b.batchId << ',' << b.facilityId << ',' << (int)b.category << ','
            << b.received << ',' << b.processed << ',' << b.recovered << '\n';
    }
    return true;
}

// Saves every file (used on exit). Keeps going if one file fails, and reports overall success.
bool saveAll() {
    bool ok = saveWastes();
    ok = saveCollections() && ok;  // call save first so a failure never skips the remaining saves
    ok = saveFacilities() && ok;
    ok = saveBatches() && ok;
    return ok;
}

// Adds one line to allocations.txt. It's a history log, so lines are only ever appended.
void appendAllocation(int collectionId, int facilityId, int category, double quantity) {
    ofstream out(ALLOCATION_FILE.c_str(), ios::app);  // ios::app = append mode, writes at the end of the file
    if (!out.is_open()) {
        printError("Cannot write " + ALLOCATION_FILE);
        return;
    }
    out << fixed << setprecision(2)
        << collectionId << ',' << facilityId << ',' << category << ',' << quantity << '\n';
}
