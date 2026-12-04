// Python value semantics that ledger.py's messages and comparisons depend on (MG-837, R6-261): str(), repr(),
// ==, truthiness, int() of a string, iteration, hashing as dict/set keys and sorted().
#pragma once

#include "json.h"

#include <stdexcept>
#include <string>
#include <vector>

namespace mgledger {

// Raised where ledger.py itself would stop with an exception (KeyError, TypeError, ValueError, ...). The command then
// prints nothing on stdout and exits 1, as the Python process does.
struct PythonError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

std::string pyStr(const Value& v);       // str(v), UTF-8
std::string pyRepr(const Value& v);      // repr(v)
std::string pyReprString(const std::string& s);
bool pyEq(const Value& a, const Value& b);
bool pyTruthy(const Value& v);
// int(s) for a str (whitespace, sign, underscores between digits); throws PythonError (ValueError) otherwise.
long long pyIntOfString(const std::string& s);
// s[start:] by code points
std::string pySliceFrom(const std::string& s, size_t start);
std::string pySliceTo(const std::string& s, size_t end);
// iter(v): list items, dict keys, str characters; TypeError otherwise
std::vector<Value> pyIter(const Value& v);
// key under which v lands in a Python dict/set; TypeError (unhashable) for list and dict
std::string pyHashKey(const Value& v);
// sorted(list); TypeError when two items cannot be ordered
std::vector<Value> pySorted(const std::vector<Value>& items);
// v.get(key, default) on a value that must be a dict (AttributeError otherwise); nullptr when absent
const Value* pyGet(const Value& v, std::string_view key);
// d[key] on a dict (KeyError / TypeError otherwise)
const Value& pyItem(const Value& v, std::string_view key);
// the value as a str, TypeError otherwise (os.fspath / Path() / str methods)
const std::string& pyRequireStr(const Value& v, const char* what);

}  // namespace mgledger
