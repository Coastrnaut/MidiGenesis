// Helpers of the Round 7 M7 entry analyses (MG-947 E13/E60/E14, MG-948 E15/E26), in their own file so the migration
// groups edit disjoint files: kept files (a file a studio call wrote with --out, or a run output the step list names in
// steps.json with its sha256; research Y4/Y6 of specs/947), Python `%` of ints and the Python repr of an exit code.
#pragma once

#include "m4common.h"

#include <optional>
#include <string>

namespace mgevidence::entries::m7 {

// A kept file named in steps.json as {path, sha256} (null: the step list found no file). The bytes when the file is in
// the run folder with that sha256; otherwise nullopt, with a technical-failure record (`kept_file.missing`,
// `kept_file.hash_mismatch`) for a named file that is absent or changed. The caller treats nullopt as the old script
// treated a missing file.
std::optional<std::string> keptBytes(const EntryInput& in, EntryOutput& out, const mg::Json& ref);
// The parsed JSON of a kept file (exit 5 `entry.validation.kept_file` when it is not JSON: the old json.loads raised,
// so the run ends not_run as before).
std::optional<mg::Json> keptJson(const EntryInput& in, EntryOutput& out, const mg::Json& ref);

// Python `a % b` of integers (floor modulo, b > 0).
std::int64_t pyMod(std::int64_t a, std::int64_t b);

// A recorded call's exit as the old scripts held it: Python None for a timeout, else the integer.
mg::Json exitJson(const m4::Call& c);

// The MG-909 refusal of a run folder without a recorded-call listing whose steps.json names studio calls
// (callsNamed): exit 7 `entry.refused.recorded.no_manifest`, as the M1-M4 entries refuse it.
void refuseWithoutListing(const EntryInput& in, bool callsNamed);
// True when steps.json names the studio call `key` (a call number, not null).
bool callNamed(const EntryInput& in, const char* key);

// Reads a repository file under steps.json `root` (a frozen input the old script read from the tree).
std::optional<std::string> rootFile(const EntryInput& in, const std::string& rel);

}  // namespace mgevidence::entries::m7
