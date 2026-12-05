// globals.cpp - the one and only definition of the shared record arrays.
#include "common.h"

WasteRecord      wastes[MAX_WASTE];
int              wasteCount = 0;  // how many slots of wastes[] are actually in use

CollectionRecord collections[MAX_COLLECTIONS];
int              collectionCount = 0;

Facility         facilities[MAX_FACILITIES];
int              facilityCount = 0;

RecyclingBatch   batches[MAX_BATCHES];
int              batchCount = 0;
