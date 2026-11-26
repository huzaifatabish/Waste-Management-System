// colors.h - ANSI escape codes for colored console output.
#ifndef COLORS_H
#define COLORS_H

#include <string>
using namespace std;
using namespace std;

const string RESET   = "\033[0m";
const string BOLD    = "\033[1m";
const string GRAY    = "\033[90m";
const string RED     = "\033[91m";
const string GREEN   = "\033[92m";
const string YELLOW  = "\033[93m";
const string BLUE    = "\033[94m";
const string MAGENTA = "\033[95m";
const string CYAN    = "\033[96m";
const string WHITE   = "\033[97m";
const string BG_GRAY = "\033[100m";
const string RESET   = "\033[0m";
const string BOLD    = "\033[1m";
const string GRAY    = "\033[90m";
const string RED     = "\033[91m";
const string GREEN   = "\033[92m";
const string YELLOW  = "\033[93m";
const string BLUE    = "\033[94m";
const string MAGENTA = "\033[95m";
const string CYAN    = "\033[96m";
const string WHITE   = "\033[97m";
const string BG_GRAY = "\033[100m";


void enableColors();

#endif
