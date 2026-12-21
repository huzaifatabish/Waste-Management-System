// common.h - shared contract for every module.
#ifndef COMMON_H  // include guard: stops this header being included twice
#define COMMON_H

#include <string>
using namespace std;

//  Waste categories 
enum Category { PLASTIC, PAPER, GLASS, METAL, ORGANIC, EWASTE, OTHER, NUM_CATEGORIES };  // NUM_CATEGORIES is last, so it equals the count (7)
//An enumeration is a user-defined type that lets us create a fixed set of named values.
// Array limits 
const int MAX_WASTE       = 1500;   // the World Bank dataset alone has 993 rows
const int MAX_COLLECTIONS = 500;
const int MAX_FACILITIES  = 100;
const int MAX_BATCHES     = 500;

// Record structures 
struct WasteRecord {
    int id;
    string city;
    string zone;          // for imported data this holds the country
    Category category;
    double quantity;      // tons
};

struct CollectionRecord {
    int id;
    string city;
    string zone;
    Category category;
    double quantity;          // tons collected
    string team;
    bool completed;           // false = PENDING, true = COMPLETED
    int allocatedFacilityId;  // -1 = not allocated yet
};

struct Facility {
    int id;
    string name;
    string type;              // Recycling, Composting, Sorting, Landfill
    string city;
    bool supports[NUM_CATEGORIES];  // supports[c] is true if category c is accepted
    double capacity;          // tons it can hold
    double currentLoad;       // tons currently allocated and not yet processed
};

struct RecyclingBatch {
    int batchId;
    int facilityId;
    Category category;
    double received;
    double processed;
    double recovered;         // remaining = received - processed (computed, not stored)
};

// Nested structure: a FacilitySummary holds a whole Facility as one of its fields,
// plus values worked out from it (used by the facility x category report).
struct FacilitySummary {
    Facility facility;     // nested struct (a copy of the facility being summarised)
    double   usedPercent;  // currentLoad / capacity x 100
    double   freeSpace;    // capacity - currentLoad, in tons
};

// Global arrays (defined once in globals.cpp) 
extern WasteRecord      wastes[MAX_WASTE];  // extern = declaration only, so every .cpp shares the same array
extern int              wasteCount;
extern CollectionRecord collections[MAX_COLLECTIONS];
extern int              collectionCount;
extern Facility         facilities[MAX_FACILITIES];
extern int              facilityCount;
extern RecyclingBatch   batches[MAX_BATCHES];
extern int              batchCount;

#endif
