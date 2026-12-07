#pragma once
// MG-927 (Round 7 G5b): JSON and number text exactly as CPython writes it, for C++ ports of experiment generators whose
// committed outputs were written by Python (`json.dumps(..., sort_keys=True, ensure_ascii=False)` with or without
// `indent`, `repr(float)`, `"%.Nf" % x`, `round(x, n)`). mg::Json::dump stays the canonical studio writer; this one is
// only for byte-identical regeneration of frozen Python-made files. Qt-free, no I/O, locale independent.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::analysis::pyjson {

// repr(x) of a finite double: shortest round-trip digits, fixed notation for decimal exponents -4..15 (at least one
// decimal), else d[.ddd]e+XX / e-XX (two exponent digits at least). Non-finite values give "NaN", "Infinity",
// "-Infinity" (json.dumps' spelling).
std::string repr(double x);
// json.dumps(v, sort_keys=True, ensure_ascii=False) (indent < 0: separators ", " and ": "), or with indent=N (item
// separator "," plus newline and N spaces per level). Integers print as integers, doubles through repr().
std::string dumps(const Json& v, int indent = -1);
// "%.<precision>f" % x (correctly rounded, as CPython).
std::string fixed(double x, int precision);
// round(x, ndigits) for ndigits >= 0 (the double nearest the correctly rounded decimal text, as CPython).
double round(double x, int ndigits);
// str(v) of a JSON value as Python prints it inside "%s": strings as is, null "None", true/false "True"/"False",
// numbers as repr; arrays and objects as their dumps text.
std::string str(const Json& v);
// The member names, in file order, of the object stored under top-level key `key` of the JSON object text `text`
// (mg::Json objects are sorted maps; Python dicts keep file order). Empty when the key or object is missing.
std::vector<std::string> objectKeyOrder(std::string_view text, std::string_view key);
// CRLF -> LF (the Python read_lf).
std::string lf(std::string_view bytes);

}  // namespace mg::analysis::pyjson
