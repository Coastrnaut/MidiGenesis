// Helpers of the Round 7 M6 entry analyses (MG-945 E05/E08, MG-946 E09/E11/E10), kept in their own file so the
// migration groups edit disjoint files: one recorded studio call as the old scripts saw it, the catalog read, the
// constants of an input and Python-compatible numbers and text.
#pragma once

#include "entry.h"

#include <optional>
#include <set>
#include <string>
#include <vector>

namespace mgevidence::entries::m6 {

// One recorded studio call: (exit code or None for a timeout, envelope or None) as `ctx.studio` returned them.
struct Call {
    mg::Json exit;                // integer, "timeout" or null (refused read)
    std::optional<mg::Json> env;  // the parsed stdout (nullopt for empty or malformed stdout)
    std::string path;             // the recorded file
    std::string refused;          // the MG-909 refusal of the read, or ""
    bool timeout() const { return exit.isString(); }
    std::int64_t code() const { return exit.isInt() ? exit.asInt() : -1; }
    // The old `code is None or not 0 <= code <= 10` test.
    bool crashed() const { return timeout() || code() < 0 || code() > 10; }
    // "timeout" / "crash exit N" as the old scripts wrote the exclusion reason.
    std::string failReason() const { return timeout() ? "timeout" : "crash exit " + std::to_string(code()); }
    // The envelope's error.code (optional key: written only on failure), or null.
    mg::Json errorCode() const;
};

struct Reader {
    const EntryInput& in;
    EntryOutput& out;

    void exclude(const std::string& unit, const std::string& reason);
    // The call of a steps.json call number. A refused read (or a number that is not an integer) is listed as a
    // technical failure; `refused` is then set and the caller excludes the unit "recorded input <reason>".
    Call call(const mg::Json& number);
    // A call whose refused read ends the whole analysis (catalog): exit 7 `entry.refused.<reason>`.
    Call callOrRefuse(const mg::Json& number, const std::string& what);
    void technicalFailure(const Call& c);
};

// The ids of a `studio --help` catalog reply: `result.commands[].id` (required on an exit-0 envelope); an empty set
// for a crashed, timed-out or envelope-less reply (the old `(catalog or {}).get(...)` default).
std::set<std::string> catalogIds(const Call& c);

std::vector<std::string> strList(const mg::Json& a);
std::vector<std::int64_t> intList(const mg::Json& a);
mg::Json strArray(const std::vector<std::string>& v);
// Python's isinstance(x, (int, float)) and not bool and finite: the value, else null (old `num`).
mg::Json num(const mg::Json& x);
// Python truthiness of a JSON value.
bool truthy(const mg::Json& x);
// Python `a == b` for JSON values (1 == 1.0, True == 1; lists and dicts element-wise).
bool pyEq(const mg::Json& a, const mg::Json& b);
// Python str() of a JSON scalar (None, True, ints, repr of floats, strings as they are).
std::string pyStr(const mg::Json& v);
// f"{x:.<digits>f}".
std::string fixed(double x, int digits);
// A double, or null for NaN (the C++ statistics' undefined values printed as Python's None).
mg::Json numOrNull(double x);

}  // namespace mgevidence::entries::m6
