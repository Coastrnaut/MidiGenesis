// Python text forms the evidence ports need (MG-912, Round 7 G2): str() and repr() of JSON values as json.loads would
// give them, str.strip()/split() on Unicode whitespace, evidence.py `_cell` and round(x, 6). Shared with MG-910/911.
#pragma once

#include "midigenesis/core/json.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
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
bool pyTruthy(const mg::Json& v);                    // bool(v)
std::string pyTypeName(const mg::Json& v);           // type(v).__name__ of the json.loads value
std::vector<std::string> pySplitlines(const std::string& s);  // str.splitlines() (every Unicode line boundary)
bool validUtf8(std::string_view s);                  // bytes.decode("utf-8") succeeds (strict: no surrogates)
std::optional<mg::Json> loadsBytes(std::string_view data);  // json.loads(bytes): a UTF-8 BOM is accepted


// A Python exception a port reproduces (type name and str()), e.g. a refused entry's "<file> malformed (<type>: <text>)".
struct PyError {
    std::string type;
    std::string text;
};
[[noreturn]] void raise(const std::string& type, const std::string& text);
std::vector<mg::Json> pyIter(const mg::Json& v);                    // iter(): list items, dict keys, str characters
const mg::Json& pyGet(const mg::Json& d, const char* key);           // d.get(key); AttributeError on a non-dict
const mg::Json& pyItem(const mg::Json& d, const std::string& key);   // d[key]; KeyError / TypeError
mg::Json pyIndex(const mg::Json& v, std::size_t i);                  // seq[i]; IndexError / TypeError
void hashable(const mg::Json& v);                                    // TypeError "unhashable type" for list/dict

// Python re character classes of str patterns, per code point: \d (Unicode Nd), \s (str.isspace), \w (alphanumeric
// or underscore; non-ASCII letters by block tables).
bool pyIsDigitCp(std::uint32_t c);
bool pyIsSpaceCp(std::uint32_t c);
bool pyIsWordCp(std::uint32_t c);
std::vector<std::uint32_t> utf8CodePoints(const std::string& s, std::vector<std::size_t>* offsets = nullptr);

}  // namespace mgevidence
