// utils.h - input validation, conversion and display helpers used by every module.
#ifndef UTILS_H
#define UTILS_H

#include <string>
#include "common.h"

// ----- Safe input (all input goes through getline) -----
string readLine(const string& prompt, bool allowEmpty = false);  // default argument: callers can leave allowEmpty out
int    readInt(const string& prompt);
int    readIntRange(const string& prompt, int low, int high);
double readPositiveDouble(const string& prompt);      // > 0
double readNonNegativeDouble(const string& prompt);   // >= 0
bool   readYesNo(const string& prompt);
Category readCategory();
void   pauseScreen();

// ----- Conversions (throw invalid_argument on bad text) -----
int    toInt(const string& text);
double toDouble(const string& text);
string toStr(int value);
string toStr(double value, int decimals = 1);

// ----- String helpers -----
string trim(const string& text);
string toLower(const string& text);
string sanitize(const string& text);             // removes commas so records stay valid CSV
bool   containsIgnoreCase(const string& text, const string& part);
string fit(const string& text, int width);       // cut long text to width
int    splitCSV(const string& line, string fields[], int maxFields);

// ----- Categories -----
string categoryName(int category);
string categoryColor(int category);
int    parseCategory(const string& name);        // -1 if unknown

// ----- Colored messages -----
void printTitle(const string& title);
void printOK(const string& msg);
void printError(const string& msg);
void printWarn(const string& msg);
void printInfo(const string& msg);
void printLine(int length, char ch = '-');
string bar(double percent, int width);           // "#####....." style bar
string percentColor(double percent);             // green / yellow / red by value

#endif
