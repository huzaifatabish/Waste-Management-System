// waste.h - public functions of waste.cpp (Member 1)
#ifndef WASTE_H
#define WASTE_H

#include <string>
#include "common.h"

void wasteMenu();
void viewAllWaste();
int  findWasteById(int id);
int  nextWasteId();
void printWasteHeader();
void printWasteRow(const WasteRecord& w);

#endif
