// Helpers of the Round 7 M8 entry analyses (MG-949: E34, E35, E36, E41, E46, E65), kept beside the M1 and M4 common
// code (entry.h, recorded.h, m4common.h) in their own file so the migration groups edit disjoint files: Python
// truthiness and `.get()` reads of JSON values, the studio catalog id set, small builders and text-mode run files.
#pragma once

#include "entry.h"
#include "m4common.h"

#include <initializer_list>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence::entries::m8 {

// Python `bool(x)` of a JSON value.
bool truthy(const mg::Json& v);
// Python `(x or {})` / `(x or [])` of a JSON value: the value when truthy, else a shared empty object or array. A
// reference, so `for (x : orArray(v).asArray())` never iterates a destroyed temporary (v must outlive the loop).
const mg::Json& orObject(const mg::Json& v);
const mg::Json& orArray(const mg::Json& v);
// Python `a == b` of two JSON scalars (1 == 1.0 == True; strings and null by value).
bool pyEq(const mg::Json& a, const mg::Json& b);

mg::Json object(std::initializer_list<std::pair<const char*, mg::Json>> kv);
mg::Json notEstimable(const std::string& reason, mg::Json coverage);

// The catalog ids of a recorded `--help` call: the old `{c.get("id") for c in ((cat or {}).get("result") or {})
// .get("commands", [])}`; `result.commands[].id` is required when the envelope has a result object (condition 10:
// src/cli/studio/studio_catalog.cpp:95 writes every catalog entry with its id). A refused or empty call gives the empty set.
std::set<std::string> catalogIds(const m4::Reader& rd, const mg::Json& callNumber);

// Path(p).write_text(text) of a run file, listed in `out.written` with its sha256.
void writeRunText(const EntryInput& in, EntryOutput& out, const std::string& name, const std::string& text);

// Python `", ".join(xs)`.
std::string join(const std::vector<std::string>& xs, const std::string& sep);

}  // namespace mgevidence::entries::m8
