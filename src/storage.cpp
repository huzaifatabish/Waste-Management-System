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

const int MAX_FIELDS = 20;

// ======================= Loading =======================

static void loadWastes() {
    ifstream in(WASTE_FILE.c_str());
    if (!in.is_open()) return;              // first run: file does not exist yet
    string line, f[MAX_FIELDS];
    int bad = 0;
    while (getline(in, line)) {
        if (trim(line).empty()) continue;
        if (wasteCount >= MAX_WASTE) { printWarn("Waste storage full, extra lines ignored."); break; }
        try {
            if (splitCSV(line, f, MAX_FIELDS) != 5)
             throw invalid_argument("wrong field count");
            WasteRecord w;
            w.id = toInt(f[0]);
            w.city = f[1];
            w.zone = f[2];
            int c = toInt(f[3]);
            if (c < 0 || c >= NUM_CATEGORIES) throw invalid_argument("bad category");
            w.category = (Category)c;
            w.quantity = toDouble(f[4]);
            wastes[wasteCount++] = w;
        } catch (invalid_argument&) {
            bad++;
        }
    }
    if (bad > 0) printWarn(toStr(bad) + " bad line(s) skipped in " + WASTE_FILE);
}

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
            c.completed = (toInt(f[6]) == 1);
            c.allocatedFacilityId = toInt(f[7]);
            collections[collectionCount++] = c;
        } catch (invalid_argument&) {
            bad++;
        }
    }
    if (bad > 0) printWarn(toStr(bad) + " bad line(s) skipped in " + COLLECTION_FILE);
}

static void loadFacilities() {
    ifstream in(FACILITY_FILE.c_str());
    if (!in.is_open()) return;
    string line, f[MAX_FIELDS];
    int bad = 0;
    while (getline(in, line)) {
        if (trim(line).empty()) continue;
        if (facilityCount >= MAX_FACILITIES) break;
        try {
            if (splitCSV(line, f, MAX_FIELDS) != 6 + NUM_CATEGORIES) throw invalid_argument("wrong field count");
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

void loadAll() {
    wasteCount = collectionCount = facilityCount = batchCount = 0;
    loadWastes();
    loadCollections();
    loadFacilities();
    loadBatches();
    printInfo("Loaded " + toStr(wasteCount) + " waste, " + toStr(collectionCount) + " collections, " +
              toStr(facilityCount) + " facilities, " + toStr(batchCount) + " batches from records/");
}

// ======================= Saving =======================

static bool openForWrite(ofstream& out, const string& path) {
    out.open(path.c_str());
    if (!out.is_open()) {
        printError("Cannot write " + path + ". Run the program from the project folder "
                   "(the one that contains records/).");
        return false;
    }
    out << fixed << setprecision(2);
    return true;
}

bool saveWastes() {
    ofstream out;
    if (!openForWrite(out, WASTE_FILE)) return false;
    for (int i = 0; i < wasteCount; i++) {
        const WasteRecord& w = wastes[i];
        out << w.id << ',' << w.city << ',' << w.zone << ',' << (int)w.category << ',' << w.quantity << '\n';
    }
    return true;
}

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

bool saveAll() {
    bool ok = saveWastes();
    ok = saveCollections() && ok;
    ok = saveFacilities() && ok;
    ok = saveBatches() && ok;
    return ok;
}

// Allocations are a history log, so new lines are appended (ios::app), never rewritten.
void appendAllocation(int collectionId, int facilityId, int category, double quantity) {
    ofstream out(ALLOCATION_FILE.c_str(), ios::app);
    if (!out.is_open()) {
        printError("Cannot write " + ALLOCATION_FILE);
        return;
    }
    out << fixed << setprecision(2)
        << collectionId << ',' << facilityId << ',' << category << ',' << quantity << '\n';
}
