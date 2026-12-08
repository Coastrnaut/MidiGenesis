// Helpers of the Round 7 M3 entry analyses (MG-938 E03/E64, MG-939 E01/E07/E44), kept beside the M1 common code
// (entry.h, recorded.h) in their own file so the groups edit disjoint files: the status of one recorded studio call as
// the old scripts classed it, the required-key readers for the envelope of an exit-0 call, Python equality of JSON
// values and small converters.
#pragma once

#include "entry.h"

#include <optional>
#include <string>
#include <vector>

namespace mgevidence::entries::m3 {

// One recorded studio call as the old script saw it: (exit code or None for a timeout, envelope or None).
struct Call {
    std::string unit;               // the unit the old script excluded on a crash or timeout
    mg::Json exit;                  // integer, "timeout" or null (refused read)
    std::optional<mg::Json> env;    // the parsed stdout (nullopt for empty or malformed stdout)
    std::string path;               // the recorded file
    std::string refused;            // the MG-909 refusal of the read, or ""
    bool timeout() const { return exit.isString(); }
    std::int64_t code() const { return exit.isInt() ? exit.asInt() : -1; }
};

struct Reader {
    const EntryInput& in;
    EntryOutput& out;

    void exclude(const std::string& unit, const std::string& reason);
    // The call of a steps.json call number (an integer); a refused read or a missing number is listed as a technical
    // failure and excluded with "recorded input <reason>" (the unit's status is then "excluded:recorded_input").
    Call call(const mg::Json& number, const std::string& unit);
    // The old `code is None or env is None` rule: a timeout or a missing envelope is excluded ("timeout" or "crash exit
    // N") and gives "excluded:timeout" / "excluded:exit N"; another non-zero exit gives `<refused>:exit N`; exit 0 with an
    // envelope gives "". A refused read gives "excluded:recorded_input".
    std::string status(const Call& c, const std::string& refusedWord);
    // The `result` object of a call that succeeded (condition 9: exit 0 without an envelope or a result is exit 5).
    const mg::Json& result(const Call& c, const std::string& what) const;
};

// Python `a == b` for JSON values (1 == 1.0, True == 1; lists and dicts element-wise).
bool pyEq(const mg::Json& a, const mg::Json& b);
std::vector<std::string> strList(const mg::Json& a);
std::vector<double> numList(const mg::Json& a);
mg::Json strArray(const std::vector<std::string>& v);
mg::Json pyNum(double x, bool asInt);  // an int-valued result kept as an int when the old value was an int
// format(x, "g") of a JSON number (an int prints as Python's f"{int:g}" does).
std::string gfmt(const mg::Json& v);

}  // namespace mgevidence::entries::m3
