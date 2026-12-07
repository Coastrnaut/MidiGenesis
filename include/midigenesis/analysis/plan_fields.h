#pragma once
// MG-928 (Round 7 G5b): the MG-716 generation-plan fields and pair comparison E42 uses, ported from
// scripts/experiments/validity.py (key_parts, section_name, plan_fields, target_fields, same, compare), and the E52
// acceptable-key rule (e52 analysis `correct`) for `studio theory key --batch`. Contract:
// specs/928-mg-928-studio-validity-paraphrase-audit/contracts/validity-commands-cli.md. Qt-free, no I/O.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::analysis::planfields {

// The field order of validity.ROBUST_FIELDS.
const std::vector<std::string>& fieldNames();
// "F# minor", "Bb_MAJOR", "E dorian" -> [pitch class, mode]; null when the text is not a key.
Json keyParts(std::string_view text);
// A sidecar section label as the studio names it in MGL ("Verse 1" -> VERSE_1, "1st" -> S_1ST).
std::string sectionName(std::string_view label);
// Fields of a plan MGL text: tempo, metre, key, genre (as given, null when empty), section_names, section_count,
// length_bars. Error plan_fields.parse when a TEMPO value or a SECTION bar count is not a number.
Result<Json> planFields(std::string_view mgl, const Json& genre);
// validity.same for one field (null-safe).
bool same(const std::string& field, const Json& a, const Json& b);
// validity.compare: per field {original, paraphrase, target, stated, verdict, target_check}. `defaults` is an object of
// fields (or null); `announced` lists field names.
Json compare(const Json& orig, const Json& para, const Json& targets, const std::string& text, const Json& defaults,
             const std::vector<std::string>& announced);
// e52 correct(): with no acceptable key, a hit only when no key is defined; else any of key and tied keys (each
// {tonic, mode}, tonic mod 12) in the acceptable set ({tonic_pc, mode}).
bool acceptableHit(const Json& key, const Json& tiedKeys, bool tied, const Json& acceptable);

}  // namespace mg::analysis::planfields
