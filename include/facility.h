// facility.h - public functions of facility.cpp (Member 2)
#ifndef FACILITY_H
#define FACILITY_H

#include <string>
#include "common.h"

void facilityMenu();
int  findFacilityById(int id);
Facility* findFullestFacility();   // pointer to the fullest facility, nullptr if none
void printFacilityHeader();
void printFacilityRow(const Facility& f);

#endif
