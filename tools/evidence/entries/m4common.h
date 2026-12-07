// Helpers of the Round 7 M4 entry analyses (MG-940 E51/E48/E49, MG-941 E42/E47), kept beside the M1 common code
// (entry.h, recorded.h) in their own file so the migration groups edit disjoint files: one recorded studio call as the
// old scripts saw it (exit code or timeout, envelope), the exclusion and technical-failure records, Python text
// formatting and small JSON builders.
#pragma once

#include "entry.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace mgevidence::entries::m4 {

// One recorded studio call: `exit` integer or "timeout" (Python None), the envelope (nullopt for empty or malformed
// stdout, as ctx.studio), or the MG-909 refusal of the read.
struct Call {
    std::string path;
    std::string refused;  // "" when the read was allowed
    bool timeout = false;
    std::int64_t code = 0;
    std::optional<mg::Json> env;
    bool ok() const { return refused.empty(); }
    // Python `str(code)` of the old scripts ("None" for a timeout).
    std::string codeText() const { return timeout ? "None" : std::to_string(code); }
};

struct Reader {
    const EntryInput& in;
    EntryOutput& out;

    void exclude(const std::string& unit, const std::string& reason) const;
    // The recorded call of a steps.json call number; a refused read (or a number that is not an integer) is listed as
    // a technical-failure record and returned with `refused` set (the caller excludes the unit with "recorded input
    // <reason>").
    Call call(const mg::Json& number) const;
    // The `result` object of an exit-0 envelope (condition 9: exit 0 without an envelope or without `result` is exit 5).
    const mg::Json& result(const Call& c, const std::string& what) const;
};

mg::Json strArray(const std::vector<std::string>& v);
std::vector<std::string> strList(const mg::Json& a);
// Python f"{x:.Nf}" of a double.
std::string fixed(double x, int digits);
// Python `str(x)` of a JSON scalar (int, float repr, None, True/False, the string itself).
std::string pyStr(const mg::Json& v);
// Python `repr(s)` of a str (single quotes unless it holds one and no double quote; backslash, newline, carriage
// return, tab and control characters escaped; other characters kept).
std::string pyReprStr(const std::string& s);
// A JSON number as Python adds it: int + int stays int, otherwise float.
mg::Json pyAdd(const mg::Json& a, const mg::Json& b);
// Python `a < b` of two JSON numbers.
bool pyLess(const mg::Json& a, const mg::Json& b);

}  // namespace mgevidence::entries::m4
