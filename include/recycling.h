// recycling.h - public functions of recycling.cpp (Member 3)
#ifndef RECYCLING_H
#define RECYCLING_H

#include <string>
#include "common.h"

void   recyclingMenu();
int    findBatchById(int id);
double recoveryRate(const RecyclingBatch* b);

#endif
