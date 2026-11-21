// storage.h - all reading/writing of files in records/.
#ifndef STORAGE_H
#define STORAGE_H

#include <string>
using namespace std;

const string WASTE_FILE      = "records/waste_records.txt";
const string COLLECTION_FILE = "records/collection_records.txt";
const string FACILITY_FILE   = "records/facilities.txt";
const string ALLOCATION_FILE = "records/allocations.txt";
const string RECYCLING_FILE  = "records/recycling_records.txt";

void loadAll();
bool saveAll();
bool saveWastes();
bool saveCollections();
bool saveFacilities();
bool saveBatches();
void appendAllocation(int collectionId, int facilityId, int category, double quantity);

#endif
