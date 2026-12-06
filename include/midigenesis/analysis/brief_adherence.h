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
#include <utility>
#include <vector>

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

// ---------------- MG-668 (R6-007) adherence instrument ----------------
// Per-field report: plan vs brief (tempo, metre, key, length, sections) and score vs plan (tempo, metre, key, length,
// sections, chords), each with pass and a signed margin (actual - requested), the realised key from the notes only
// (estimateKey with KeyEvidence::NotesOnly; the only key evidence of a verdict), the shipped estimate
// (KeyEvidence::NotesAndFinalChord) labelled `shipped`, and chord fit per track. Wraps promptAdherence,
// evaluateStructureAdherence, estimateKey and melodyChordFitByTrack; changes none of them. Used by `studio adherence`
// and the MCP tool evaluate.adherence (input `plan`). Contract: docs/lab/engineering/rounds/round6/contracts/adherence.md.
inline constexpr const char* kInstrumentSchema = "midigenesis.adherence_instrument/1";
inline constexpr const char* kBriefTargetsSchema = "midigenesis.r6.brief_targets.v1";
inline constexpr double kChordFitThreshold = 0.5;  // chord_tone_time; uncalibrated, descriptive

struct SectionTarget {
    std::string label;
    int bars = 0;
};

// Normalised targets of a brief or the declarations of a plan. A field without value is not given.
struct AdherenceTargets {
    std::string source;  // brief_targets | brief | mgl | plan
    std::optional<double> tempo;
    std::optional<std::pair<int, int>> metre;
    std::optional<KeySignature> key;
    std::optional<int> lengthBars;
    std::optional<double> lengthSeconds;  // brief/1 duration_seconds only
    std::optional<std::vector<SectionTarget>> sections;
    std::vector<std::pair<std::string, bool>> statedInText;  // sidecar only: field -> stated in the prose
};

// A `midigenesis.r6.brief_targets.v1` sidecar (strict fields) or a `midigenesis.brief/1` object.
// Errors: adherence.brief.* (as adherenceBriefFromJson), adherence.brief.type (not a JSON object).
Result<AdherenceTargets> adherenceTargetsFromJson(const Json& j);
// JSON text only (optional BOM). Errors: adherence.brief.type (not JSON), then as adherenceTargetsFromJson.
Result<AdherenceTargets> adherenceTargetsFromText(std::string_view text);
AdherenceTargets adherenceTargetsFromBrief(const AdherenceBrief& b);

struct InstrumentPlan {
    AdherenceTargets targets;  // declared TEMPO (first), METER (first), KEY, SECTIONs; lengthBars = sum of section bars
    Composition realised;      // compiled with seed 1: chord map and length when no section is declared
};
// Errors: adherence.plan.load (does not load; first diagnostic), adherence.plan.compile (does not compile),
// adherence.plan.size (> 256 KiB).
Result<InstrumentPlan> instrumentPlanFromMgl(std::string_view text);

// The report (`midigenesis.adherence_instrument/1`). `brief` may be null (no plan_vs_brief part).
// Errors: adherence.bad_request (the wrapped structure check refuses the plan's sections).
Result<Json> adherenceInstrumentJson(const AdherenceTargets* brief, const InstrumentPlan& plan, const Composition& score);

// The instrument's `score_vs_plan` part with the brief targets standing in for the plan (plan = brief, realised =
// score): the per-field verdicts of a song against a brief. Used by the MG-674 re-check and the MG-678 form check.
Result<Json> scoreVsTargets(const AdherenceTargets& brief, const Composition& score);

// ---------------- MG-678 (R6-045) requested-form completion check ----------------
// After a plan ended normally (stated by the caller, not inferred), the delivered song is compared with the brief on
// sections (count and bars per section), length (within one bar) and tempo (within 0.5 BPM) through the instrument's
// rules. Field status: delivered | missing | not_stated (the brief does not state it; never makes the form
// incomplete). Result status: complete | incomplete | not_checked (the plan did not end normally; carries the stop
// reason; never complete). Fields in order sections, length, tempo.
struct FormField {
    std::string field;
    std::string status;
    std::string requested;
    std::string delivered;
};
struct RequestedForm {
    std::string status;
    std::string stopReason;
    std::vector<FormField> fields;
    std::vector<std::string> missing() const;
    Json toJson() const;  // {"status", "stop_reason", "fields": [{"field", "status", "requested", "delivered"}]}
};
Result<RequestedForm> checkRequestedForm(const AdherenceTargets& brief, const Composition& delivered, bool endedNormally,
                                         std::string stopReason = {});

}  // namespace mg::analysis
