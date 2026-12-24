#pragma once
// MGL JSON Schema (MG-163). Contract: specs/163-mg-163-mgl-schema-tooling/contracts/schema-tooling.md and mgl-ast-v1.md §9.12.
// mglJsonSchema() describes MGL version 1 JSON plans (contract §3 and the §9 additions) as a JSON Schema draft 2020-12
// document built from one field table that mirrors the closed loader. The canonical text is pinned by revision and SHA-256:
// any change to the schema must bump kMglSchemaRevision and kMglSchemaSha256 together (a unit test recomputes the hash).
// The schema is necessary, not sufficient: ranges, power-of-two denominators, cross references, the title byte limit and theory
// checks remain loader/semantic rules. validateJsonSchema implements the keyword subset the schema uses; it never fetches
// anything ($schema/$id are identifiers only). Part of mg_core: no Qt, no I/O.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

inline constexpr const char* kMglSchemaId = "urn:midigenesis:mgl:1";
inline constexpr int kMglSchemaRevision = 11;  // 2: MG-617 overrides[*].theme; 3: MG-620 follow.mode; 4: genre, patch pressure, themes[*].meter; 5: channels;
                                              // 6: scale, sections[*].velocity and levels, themes[*].pickup, transform diatonic,
                                              // tracks[*].drum_map and max_leap, overrides[*].controllers;
                                              // 7: arrange, sections[*].ending, ending_beat, ending_bars, tracks[*].key_change; 8: style (MG-1959); 9: tuning (MG-1424); 10: tracks[*].overrides[*].anchors (MG-3812); 11: cue_seconds (MG-2339), follow.mode relative (MG-2592), overrides[*].theme_transforms (MG-2370)
inline constexpr const char* kMglSchemaSha256 = "9b83366c8514bcb51fa0cb81616956ee0773209dc9ec17fd1e888d555f0a5858";
// The schema SHA-256 of revision 10. Requests that were registered with that revision keep naming it (modelReferenceRevision10).
inline constexpr const char* kMglSchemaSha256Revision10 = "3effb0fadadc978bab9d1c4670f0c05252c2677ae06963814a2275be312ef52b";

Json mglJsonSchema();
std::string mglSchemaText();  // mglJsonSchema().dump(2) + "\n" (sorted keys, LF)

// Subset validator: type, properties, required, additionalProperties, propertyNames, items, minItems, enum, const, pattern
// (ECMAScript), minLength/maxLength (code points), minimum/maximum, oneOf, $ref ("#/$defs/<name>" of the root schema);
// annotations $schema, $id, $defs, title, description, $comment are ignored. Other keywords: mgl.jsonschema.unsupported.
// Codes: mgl.jsonschema.type|required|additional|enum|const|pattern|pattern_bound|min_items|length|range|one_of|ref|
// unsupported|too_deep. MG-1032 bounds on `pattern`: a pattern over 256 bytes, with a back-reference (\1..\9, \k<) or with a
// group repeated by *, + or {n,} whose content has an alternative made only of quantified atoms is unsupported and not run;
// a value over 4,096 bytes gives pattern_bound and is not matched.
std::vector<Diagnostic> validateJsonSchema(const Json& schema, const Json& value, std::size_t maxDiagnostics = 100);
// MG-1032: the number of compiled patterns cached for the calling thread (at most 64).
std::size_t schemaPatternCacheSize();

}  // namespace mg::mgl
