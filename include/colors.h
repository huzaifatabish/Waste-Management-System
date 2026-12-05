// colors.h - ANSI escape codes for colored console output.
#ifndef COLORS_H
#define COLORS_H

#include <string>

// \033 is the ESC character; printing "ESC[<code>m" makes the terminal change color or style.
const std::string RESET   = "\033[0m";
const std::string BOLD    = "\033[1m";
const std::string GRAY    = "\033[90m";
const std::string RED     = "\033[91m";
const std::string GREEN   = "\033[92m";
const std::string YELLOW  = "\033[93m";
const std::string BLUE    = "\033[94m";
const std::string MAGENTA = "\033[95m";
const std::string CYAN    = "\033[96m";
const std::string WHITE   = "\033[97m";
const std::string BG_GRAY = "\033[100m";

// Turns on ANSI color support in the Windows 10+ console (no effect elsewhere).
void enableColors();

#endif