// Python text forms the evidence ports need (MG-912, Round 7 G2): str() and repr() of JSON values as json.loads would
// give them, str.strip()/split() on Unicode whitespace, evidence.py `_cell` and round(x, 6). Shared with MG-910/911.
#pragma once

#include "midigenesis/core/json.h"

#include <string>
#include <vector>

namespace mgevidence {

std::string pyStr(const mg::Json& v);     // str(v): strings as is, None/True/False, floats as repr, lists/dicts repr
std::string pyReprAll(const mg::Json& v); // repr(v) of any JSON value (dict keys in sorted order: mg::Json is sorted)
std::string pyReprStr(const std::string& s);  // repr(str)
std::string pyStrip(const std::string& s);    // str.strip() (Unicode whitespace)
std::vector<std::string> pySplit(const std::string& s);  // str.split() (Unicode whitespace, no empty fields)
std::string asciiLower(std::string s);        // str.lower() for the ASCII letters (the prefixes compared are ASCII)
bool startsWith(const std::string& s, const std::string& prefix);
bool endsWith(const std::string& s, const std::string& suffix);
std::string replaceAll(std::string s, const std::string& from, const std::string& to);
std::string cell(const mg::Json& v);          // evidence._cell
double pyRound(double x, int places);         // round(x, places) for finite x (correctly rounded %.<places>f)
bool pyEqual(const mg::Json& a, const mg::Json& b);  // Python == of json.loads values (1 == 1.0 == True)
std::string pyFormatG(double x, const char* spec);   // "%" formatting of a float, e.g. "%.6g" (nan/inf as Python)

}  // namespace mgevidence
