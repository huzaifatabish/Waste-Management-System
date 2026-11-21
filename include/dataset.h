// dataset.h - public functions of dataset.cpp (Member 1)
#ifndef DATASET_H
#define DATASET_H

#include <string>
#include "common.h"

const string WASTE_DATASET       = "datasets/waste_generation.csv";
const string COMPOSITION_DATASET = "datasets/waste_composition.csv";
const string RECYCLING_DATASET   = "datasets/recycling_statistics.csv";

void datasetMenu();
void importWasteGeneration();

#endif
