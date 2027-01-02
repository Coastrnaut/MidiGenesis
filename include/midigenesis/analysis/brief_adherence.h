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

// MG-1054: an explicit register range of a role (MIDI 0..127, low <= high); a note outside it is a hard finding.
struct RoleRange {
    TrackRole role = TrackRole::Other;
    int low = 0;
    int high = 127;
};

// MG-1445: an ask of the brief that no adherence item measures (a mood word, a plan theme, a free-text `asks` entry,
// a field checked only by the located findings, or an MGL label declared but not measured). Listed in the `asks` part
// of the report as unmeasured, never counted as met.
struct UnmeasuredAsk {
    std::string ask;        // mood | theme | ask | role_ranges | chromaticism | genre | scale | tempo | meter
    std::string source;     // prompt | plan | brief | mgl
    std::string requested;  // the text of the ask
    std::string reason;     // why it is unmeasured, in words
};
inline constexpr std::size_t kMaxBriefAsks = 64;
inline constexpr std::size_t kMaxBriefAskBytes = 200;

struct AdherenceBrief {
    std::optional<ai::ConstraintSet> prompt;       // MG-084 items (tempo, key, meter, duration, genre, instruments)
    std::optional<StructureRequest> structure;     // MG-271 items (sections, roles, excluded pitch classes)
    std::string source;                            // "json" | "mgl"
    std::vector<RoleRange> roleRanges;             // MG-1054 brief field role_ranges (findings only)
    std::string chromaticism = "none";             // MG-1054 brief field chromaticism: none | passing | free
    std::vector<UnmeasuredAsk> unmeasured;         // MG-1445: asks no item measures, in report order
    // MG-4254: the reading the prompt was read with (the brief's `reading` mark; absent = Earlier, as when it was stored)
    // and whether the mark was there. A text typed now is a brief marked with ai::kNewestRequestReading.
    ai::RequestReading reading = ai::RequestReading::Earlier;
    bool readingMarked = false;
    std::string promptText;  // the prompt as written (for the reading note)
    bool empty() const { return !prompt && !structure && roleRanges.empty() && chromaticism == "none" && unmeasured.empty(); }
};

// Brief JSON fields (all optional, at least one; unknown fields are refused):
//   schema ("midigenesis.brief/1"), prompt (text, compiled offline by ai::compilePrompt), tempo (BPM), key ("D minor",
//   "D:minor" or "D"), meter ("3/4"), duration_seconds, genre (preset id), instruments (role names) - explicit fields
//   override what the prompt says; plan (an MG-065 song plan object: its tempo, key, meter and genre become MG-084
//   items unless given explicitly, its sections and track roles the MG-271 request); sections ([{label, bars, energy,
//   required_roles, excluded_roles, motif_return, theme_return (MG-2376), key}], replace the plan's), required_roles, excluded_roles,
//   excluded_pitch_classes (0..11), energy_tolerance (>= 0); MG-1054: role_ranges ([{role, low, high}], MIDI 0..127,
//   low <= high), chromaticism ("none" | "passing" | "free") and sections[].silent (boolean); MG-1445: asks (an array
//   of 1..64 free-text asks, 1..200 characters each after trimming, listed as unmeasured: no metric measures them);
//   MG-4254: reading (a whole number from 2 to ai::kNewestRequestReading: how the prompt is read; absent = 1, the
//   earliest reading, as a stored brief; other values adherence.brief.value). The report's prompt object names the
//   reading and, for an unmarked brief that the newest reading reads differently, a reading_note.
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
// MG-4254: the brief object of a text typed now (`adherence --prompt`, the studio adherence card): {prompt, reading:
// the newest reading}, read as a new song brief is planned.
Json typedBriefJson(const std::string& text);
// MG-4254: "" for a marked brief or one the readings read alike; else the note naming what the newest reading reads
// differently (the words of ai::earlierReadingDifferences) and how to ask for it.
std::string briefReadingNote(const AdherenceBrief& brief);

// The adherence document: {schema, source, prompt: {score, hard_violations, items[...]}, structure: {score,
// hard_violations, soft_violations, items[...]}, asks, note}; a part the brief does not state is left out.
// MG-1445 `asks`: {items: [{ask, source, requested, status (met | not_met | unmeasured), reason?}], met, not_met,
// unmeasured, total, note}: every prompt and structure item (a key item whose verdict was not run is unmeasured), then
// brief.unmeasured. Unmeasured asks are never counted as met; the prompt and structure parts and scores are unchanged.
// Contract: specs/1445-mg-1445-brief-adherence-report-musician-present-part-2/contracts/adherence-asks.md.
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
    std::optional<int> reading;  // MG-4254: the reading of a brief/1 prompt (absent: no prompt); the report's brief_reading
};

// A `midigenesis.r6.brief_targets.v1` sidecar (strict fields) or a `midigenesis.brief/1` object.
// Errors: adherence.brief.* (as adherenceBriefFromJson), adherence.brief.type (not a JSON object).
Result<AdherenceTargets> adherenceTargetsFromJson(const Json& j);
// JSON text only (optional BOM). Errors: adherence.brief.type (not JSON), then as adherenceTargetsFromJson.
Result<AdherenceTargets> adherenceTargetsFromText(std::string_view text);
AdherenceTargets adherenceTargetsFromBrief(const AdherenceBrief& b);

// MG-2724: the PICKUP a plan asks for.
struct PickupTarget {
    std::string length;  // canonical fraction, as "1/4"
    Rational quarters;   // the same in quarter notes
};

struct InstrumentPlan {
    AdherenceTargets targets;  // declared TEMPO (first), METER (first), KEY, SECTIONs; lengthBars = sum of section bars
    Composition realised;      // compiled with seed 1: chord map and length when no section is declared
    std::optional<PickupTarget> pickup;  // set only when the plan has PICKUP; the report then has a `pickup` part
};
// Errors: adherence.plan.load (does not load; first diagnostic), adherence.plan.compile (does not compile),
// adherence.plan.size (> 256 KiB).
Result<InstrumentPlan> instrumentPlanFromMgl(std::string_view text);

// The report (`midigenesis.adherence_instrument/1`). `brief` may be null (no plan_vs_brief part).
// Errors: adherence.bad_request (the wrapped structure check refuses the plan's sections).
Result<Json> adherenceInstrumentJson(const AdherenceTargets* brief, const InstrumentPlan& plan, const Composition& score);

// MG-2632 (extends MG-668, AC-2): the omitted-target baseline of an instrument report. A song gets these values when
// its plan states no TEMPO, METER or KEY, so a target equal to one of them is met without being asked for. Returns
// {defaults {tempo, metre, key}, note, fields [{part, field, requested, default, target_is_default, pass}],
// attainment {given, passed, given_beyond_default, passed_beyond_default}} over the given fields of plan_vs_brief and
// score_vs_plan (tempo, metre and key are listed; every given field is counted; a null pass is given, not passed).
// Reads the report only; changes no verdict. Contract:
// specs/2632-mg-2632-extends-mg-668-adherence-instrument-in-the-studio-cli-and-mc/contracts/baseline.md.
inline constexpr double kDefaultTempoBpm = 120.0;
inline constexpr const char* kDefaultMetre = "4/4";
inline constexpr const char* kDefaultKey = "C major";
Json adherenceBaselineJson(const Json& instrumentReport);

// MG-1878: brief adherence by constraint load over many instrument reports. A song's load is the number of given
// fields of its plan_vs_brief part, else of its score_vs_plan part. Returns {schema, rows [{load, songs, given, passed,
// songs_all_passed, rate}] ascending by load, totals {songs, given, passed, songs_all_passed, rate}, songs [{index,
// part, load, passed}], skipped [index], note}. The rate is passed/given over fields (6 decimals, null when nothing is
// given); a null pass is given, not passed; a song with load 0 never counts as all passed. Inputs whose schema is not
// midigenesis.adherence_instrument/1 are skipped. Reads only; descriptive, changes no verdict.
// Contract: specs/1878-mg-1878-mgl-plan-and-diagnostics-researcher-present/contracts/adherence-load.md.
inline constexpr const char* kAdherenceLoadSchema = "midigenesis.adherence_load/1";
Json adherenceByConstraintLoadJson(const std::vector<Json>& reports);

// The instrument's `score_vs_plan` part with the brief targets standing in for the plan (plan = brief, realised =
// score): the per-field verdicts of a song against a brief. Used by the MG-674 re-check and the MG-678 form check.
Result<Json> scoreVsTargets(const AdherenceTargets& brief, const Composition& score);

// ---------------- MG-678 (R6-045) requested-form completion check ----------------
// After a plan ended normally (stated by the caller, not inferred), the delivered song is compared with the brief on
// sections (count and bars per section), length (within one bar) and tempo (within 0.5 BPM) through the instrument's
// rules. Field status: delivered | missing | not_stated (the brief does not state it; never makes the form
// incomplete). Result status: complete | incomplete | not_checked (the plan did not end normally; carries the stop
// reason; never complete). Fields in order sections, length, tempo.
// MG-2648: beside the three fields (which stay as they are), a section-order finding: the brief's section labels
// against the delivered labels, position by position up to the shorter list, ignoring letter case and surrounding
// spaces: delivered | missing (requested and delivered orders comma-joined, firstDifference the 1-based first differing
// position) | not_stated (the brief states no section labels, or the result is not_checked). missing makes the result
// incomplete. Every result carries a fixed scope statement (what is checked, what is not established).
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
    FormField sectionOrder{"section_order", "not_stated", "", ""};  // MG-2648
    int firstDifference = 0;  // MG-2648: 1-based, 0 when none
    std::vector<std::string> missing() const;  // the missing fields, then "section_order" when it is missing
    // {"fields": [{"delivered", "field", "requested", "status"}], "scope": {"checks", "not_established"},
    //  "section_order": {"delivered", "field", "first_difference", "requested", "status"}, "status", "stop_reason"}
    Json toJson() const;
};
Result<RequestedForm> checkRequestedForm(const AdherenceTargets& brief, const Composition& delivered, bool endedNormally,
                                         std::string stopReason = {});

// ---------------- MG-1968: brief form check ----------------
// A song against the form a brief asked for (contract
// specs/1968-mg-1968-mgl-plan-and-diagnostics-system-guard-part-2-of--part-2/contracts/brief-form.md): key (the song's
// declared opening key; minor = aeolian, major = ionian), tempo (the opening tempo at MIDI resolution) and metre (every
// metre of the song) exactly, the section count within min..max and the length in seconds within the tolerance
// (default 10% of the target). Fields in order key, tempo, meter, sections, length: pass | fail | not_stated.
inline constexpr const char* kBriefFormSchema = "mg.brief_form/1";
inline constexpr const char* kBriefFormVerdictSchema = "mg.brief_form_verdict/1";
struct BriefForm {
    std::optional<KeySignature> key;
    std::optional<double> tempo;
    std::optional<std::pair<int, int>> meter;
    std::optional<int> sectionsMin, sectionsMax;
    std::optional<double> lengthSeconds, lengthToleranceSeconds;
};
struct BriefFormField {
    std::string field, status, requested, delivered;
};
struct BriefFormVerdict {
    std::string status;  // pass | fail
    std::vector<BriefFormField> fields;
    std::size_t tempoChanges = 0;  // tempo events after the opening one
    Json toJson() const;
};
// Errors: brief_form.schema, brief_form.field, brief_form.type, brief_form.value, brief_form.empty.
Result<BriefForm> briefFormFromJson(const Json& j);
BriefFormVerdict checkBriefForm(const BriefForm& form, const Composition& song);

// ---------------- MG-923 (Round 7 G4): brief attribute verdicts and key_met ----------------
// Ports of the experiment pipeline's attribute rules, so `studio lab attributes` gives exactly what the scripts gave:
// corpus.key_met (scripts/experiments/corpus.py), corpus.brief_targets, e63 brief_attrs, and the verdict rules of
// e56 (`verdicts`: tempo and metre from plan_vs_brief, key from the notes-only realised and the declared key), e57
// (`judge`: tempo within 0.5 BPM of the realised score tempo, metre equal, key met is True) and e63 (`text_attrs` and
// `verdicts`: only attributes the prompt text states; key_tonic judged with a church mode only, mode judged with its
// tonic). Attribute rows use the R6-220 sidecar shape {id, tempo, key_tonic {value, pc}, mode, metre, genre}, each
// {value, source} or null. The adherence document is the one `studio adherence` prints (adherenceInstrumentJson).
inline constexpr const char* kLabAttributesSchema = "mg.lab_attributes/1";
// e57/e63 NEUTRAL plan: the plan `studio adherence` is given when only the score's realised values are read.
inline constexpr const char* kLabNeutralPlan = "MGL 1\nTEMPO 120\nMETER 4/4\nSECTION A 8 BARS\n";

enum class AttributeRule { E56, E57, E63 };

// corpus.key_met: a realised key "F# minor" against the stated tonic (and mode where stated). nullopt when no tonic is
// stated or the realised key does not parse. Error lab.attributes.mode for a stated mode outside the nine modes (the
// script raised there).
Result<std::optional<bool>> attributeKeyMet(const Json& realisedKey, const Json& attrs);
// corpus.brief_targets: an attribute row as a midigenesis.r6.brief_targets.v1 brief (stated tempo, metre, key + mode).
Json briefTargetsFromAttributes(const Json& attrs);
// e63 brief_attrs: a midigenesis.r6.brief_targets.v1 document as an attribute row with id `id`.
Json attributesFromBriefTargets(const Json& doc, const std::string& id);
// The verdicts of `rule` for one attribute row against one adherence document: {schema, rule, attributes[{name,
// stated, realised, met}], key_met, tempo_pass, metre_pass, share, all_met, realised{key, tempo, metre}} and, for e56,
// declared[{name, stated, realised, met}] and declared_key_met. Errors: lab.attributes.mode, lab.attributes.tempo
// (a stated tempo that is not a number).
Result<Json> labAttributeVerdicts(AttributeRule rule, const Json& attrs, const Json& adherence);

// ---------------- MG-1054 (Round 8 F13-a): notes-only key verdict ----------------
// The one key-verdict rule of the findings key check and the instrument's score_vs_plan.key field (REV-12 item 1,
// P06 D5/D6, FB-029). Reads only estimateKeyWith(c, {KeyMode::NotesOnly}); the declared key and the chord map never
// count. Undefined estimate -> not_estimable (reason empty | flat_distribution); tie -> ambiguous (reason tie, tied
// keys listed); third share (weight on tonic+3 and tonic+4 over the total of the estimate's weighted histogram) below
// kKeyThirdShareMin -> ambiguous (reason third_poor, mode undecided, tonic kept); otherwise a major- or minor-family
// target is met when tonic and family are equal (rule tonic_and_mode), any other mode when tonic and scale
// pitch-class set are equal (rule tonic_and_pitch_class_set).
// MG-4920 (V2, the default): the estimate names only major and minor keys, so a target in another mode could never be met.
// V2 doesn't judge it: not_estimable, reason kKeyModeNotJudged, rule modes_not_judged_v2, the estimate kept. Every other
// target gives the same result under both rules; V1 stays callable for values recorded under it.
inline constexpr double kKeyThirdShareMin = 0.05;

struct KeyVerdict {
    std::string status;                 // met | violated | ambiguous | not_estimable
    std::string rule;                   // tonic_and_mode | tonic_and_pitch_class_set
    std::string reason;                 // "" | empty | flat_distribution | tie | third_poor | mode_not_judged
    std::optional<KeySignature> realised;  // the D7 key; nullopt when not estimable
    std::string realisedText;           // "E major", "D undecided" (third_poor), "" when not estimable
    std::vector<KeySignature> tiedKeys; // empty unless tied
    bool targetInTie = false;
    std::optional<double> score;        // correlation of the realised key
    std::optional<double> margin;       // to the runner-up
    double thirdShare = 0.0;
};
enum class KeyVerdictRule { V1, V2 };
inline constexpr const char* kKeyModeNotJudged = "mode_not_judged";
KeyVerdict keyVerdictNotesOnly(const KeySignature& target, const Composition& c, KeyVerdictRule rule = KeyVerdictRule::V2);
// False for a mode whose notes are neither those of the major nor those of the minor scale on its root.
bool keyModeJudged(const KeySignature& key);
// "the key can't be judged for this mode; the estimate from the notes names only major and minor keys, here C major"
std::string keyModeNotJudgedText(const std::string& estimatedKey);
// "D minor" text of a key (sharps or flats by key), as the adherence instrument prints it.
std::string adherenceKeyText(const KeySignature& k);

}  // namespace mg::analysis
