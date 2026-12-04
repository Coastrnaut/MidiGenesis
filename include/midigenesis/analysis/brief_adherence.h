#pragma once
// Brief adherence (research mismatch item 11a, 2026-12-03): the product route to the MG-084 `promptAdherence` and the
// MG-271 `evaluateStructureAdherence` checks, which were reachable only from test tools. A brief (JSON
// `midigenesis.brief/1` or an MGL plan text) is turned into the MG-084 constraint set and the MG-271 structure request
// and both are evaluated against a composition; the result is one JSON document (`midigenesis.adherence/1`). Used by
// the CLI verb `midigenesis adherence` and the MCP tool `evaluate.adherence`. Read-only, deterministic, offline,
// Qt-free: a prompt text is compiled by the deterministic MG-064 prompt compiler, never sent anywhere.
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/ai/ai.h"
#include "midigenesis/analysis/structure_adherence.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kBriefSchema = "midigenesis.brief/1";
inline constexpr const char* kAdherenceSchema = "midigenesis.adherence/1";
inline constexpr std::size_t kMaxBriefPromptBytes = 4000;
inline constexpr std::size_t kMaxBriefMglBytes = 256u * 1024u;

struct AdherenceBrief {
    std::optional<ai::ConstraintSet> prompt;       // MG-084 items (tempo, key, meter, duration, genre, instruments)
    std::optional<StructureRequest> structure;     // MG-271 items (sections, roles, excluded pitch classes)
    std::string source;                            // "json" | "mgl"
    bool empty() const { return !prompt && !structure; }
};

// Brief JSON fields (all optional, at least one; unknown fields are refused):
//   schema ("midigenesis.brief/1"), prompt (text, compiled offline by ai::compilePrompt), tempo (BPM), key ("D minor",
//   "D:minor" or "D"), meter ("3/4"), duration_seconds, genre (preset id), instruments (role names) - explicit fields
//   override what the prompt says; plan (an MG-065 song plan object: its tempo, key, meter and genre become MG-084
//   items unless given explicitly, its sections and track roles the MG-271 request); sections ([{label, bars, energy,
//   required_roles, excluded_roles, motif_return, key}], replace the plan's), required_roles, excluded_roles,
//   excluded_pitch_classes (0..11), energy_tolerance (>= 0).
// Errors: adherence.brief.field (unknown field), adherence.brief.type, adherence.brief.value, adherence.brief.empty,
// adherence.brief.plan (the plan object does not validate), adherence.brief.schema.
Result<AdherenceBrief> adherenceBriefFromJson(const Json& j);
// An MGL plan or song text as a brief: KEY, the first TEMPO and METER become MG-084 items; SECTIONs (label, bars,
// energy) and the ROLEs of the tracks the MG-271 request (sections in order, roles required in the song).
// Errors: adherence.brief.mgl (does not load; the message carries the first diagnostic), adherence.brief.empty.
Result<AdherenceBrief> adherenceBriefFromMgl(std::string_view text);
// Reads the brief from text: a JSON object (first non-space character '{') is a brief, unless it carries mgl_version
// (an MGL JSON document); anything else is read as MGL text.
Result<AdherenceBrief> adherenceBriefFromText(std::string_view text);

// The adherence document: {schema, source, prompt: {score, hard_violations, items[...]}, structure: {score,
// hard_violations, soft_violations, items[...]}, note}; a part the brief does not state is left out.
// Errors: the MG-271 request errors (adherence.bad_request), adherence.brief.empty.
Result<Json> briefAdherenceJson(const AdherenceBrief& brief, const Composition& c);

}  // namespace mg::analysis
