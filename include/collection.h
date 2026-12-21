// collection.h - public functions of collection.cpp 
#ifndef COLLECTION_H
#define COLLECTION_H

#include <string>
#include "common.h"

void collectionMenu();
int  findCollectionById(int id);
CollectionRecord* findFirstPending();   // pointer to first pending collection, nullptr if none
void printCollectionHeader();
void printCollectionRow(const CollectionRecord& c);

#endif
