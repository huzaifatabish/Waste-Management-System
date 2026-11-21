// collection.h - public functions of collection.cpp (Member 2)
#ifndef COLLECTION_H
#define COLLECTION_H

#include <string>
#include "common.h"

void collectionMenu();
int  findCollectionById(int id);
void printCollectionHeader();
void printCollectionRow(const CollectionRecord& c);

#endif
