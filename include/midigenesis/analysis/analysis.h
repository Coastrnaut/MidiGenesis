#pragma once
// Evaluation (MG-077..MG-086): hard validation gate, explained metrics, prompt adherence, originality screening
// and composite scores. Metrics are explained estimates, not aesthetic truth.
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/validate.h"

namespace mg::analysis {

// ---------------- MG-077 hard gate ----------------
// MG-618: a REGISTER the plan declared for a track (by name); quoted in range reasons, ignored when low > high.
struct DeclaredRegister {
    int low = 0;
    int high = 127;
    std::string text;  // as written, e.g. "D1..D3"
};
struct GateConfig {
    std::vector<TrackRole> requiredRoles;
    std::optional<int> exactBars;               // song length in bars
    bool enforceInstrumentRanges = true;
    std::vector<TrackRole> rangeExceptions;     // artistic exceptions: roles allowed outside instrument range
    const Composition* lockReference = nullptr; // locked tracks/notes must be identical to this reference
    ValidationOptions validation;
    std::map<std::string, DeclaredRegister> declaredRegisters;  // MG-618: by track name
    int maxRangeReasonsPerTrack = 32;                           // MG-618: then one summary reason per track
};
// MG-4139: the range check judges a program catalogued under another role by that instrument (version 2; version 1 used
// the role default). Verdicts written before keep what they say.
inline constexpr int kRangeCheckVersion = 2;
// MG-4139: the range one track was judged by. source: "program", "tuning" or "role_default".
struct RangeUse {
    std::string track;
    std::string instrument;
    int low = 0;
    int high = 127;
    std::string source;
};
struct GateResult {
    bool passed = false;
    std::vector<Diagnostic> diagnostics;
    int rangeCheckVersion = kRangeCheckVersion;  // MG-4139
    std::vector<RangeUse> ranges;                // MG-4139: one per range-checked track, in track order
};
// Reports every failing condition (MG-618): structure, roles, duration, each out-of-range note (capped per track with a
// summary naming the instrument range used and its source), locks.
GateResult hardGate(const Composition& c, const GateConfig& cfg);
// MG-618: the error-severity diagnostics as [{code, message, track, tick}] for the CLI and export surfaces.
Json gateReasonsJson(const Composition& c, const GateResult& g);
// MG-4139: {"tracks": [{high, instrument, low, source, track}], "version": 2}, the ranges the range check used.
Json gateRangesJson(const GateResult& g);

// ---------------- MG-078..MG-083 metrics ----------------
enum class MetricCategory { Harmony, Melody, Rhythm, Arrangement, LongForm, Expression };
std::string categoryName(MetricCategory c);
struct MetricResult {
    std::string id;
    MetricCategory category;
    double value = 0.0;       // normalized 0..1, higher = more of the measured property (not necessarily "better")
    double confidence = 0.0;  // 0..1, based on how much material was measured
    bool unknown = false;     // insufficient data: must not be scored as zero
    std::string explanation;
};
struct MetricInfo { std::string id; MetricCategory category; std::string description; };
const std::vector<MetricInfo>& metricCatalog();  // the 39 named baseline metrics; the metric registry (metricRegistry(), metric_registry.h) holds every registered metric
std::vector<MetricResult> computeMetrics(const Composition& c);
// MG-3527 (lead 2026-12-18, option a): the four metrics whose missing input became unknown in mg.metrics.v2, reported
// exactly as v1 did (known, the legacy value and v1 detail); every other metric equals computeMetrics. Only the chart
// scorer, the MIDI scorer of suggest, metric localization (suggest's slices), the chart identity check and the
// `analyze` CLI read it.
std::vector<MetricResult> computeMetricsLegacyV1(const Composition& c);
std::optional<MetricResult> findMetric(const std::vector<MetricResult>& r, const std::string& id);
// MG-3606: the 5th and 95th percentile pitched velocities behind expression.velocity_range, by the same rule;
// nullopt below four pitched notes (where the metric is unknown).
std::optional<std::pair<int, int>> velocityPercentiles(const Composition& c);

// MG-617 whole-song melody line shared by every melody metric. Melody tracks: every non-empty pitched Lead-role track;
// without one, every non-empty pitched non-Bass track holding a note tagged with a theme or motif id; without those,
// the pitched track with the highest mean pitch (first on ties). The line merges the melody tracks keeping the highest
// note per onset (equal pitch: the earlier track in score order).
enum class MelodySourceKind { Lead, Theme, Fallback, None };
struct MelodySource {
    MelodySourceKind kind = MelodySourceKind::None;
    std::vector<std::string> tracks;  // melody track names in score order
    std::string note;                 // says "no Lead-role track" for Theme, Fallback and None
};
std::string melodySourceKindName(MelodySourceKind k);  // lead | theme | fallback | none
MelodySource melodySource(const Composition& c);
std::vector<Note> melodyNotes(const Composition& c);

// Utility used by metrics and adherence: Krumhansl-Schmuckler key estimate over the duration-weighted pitch-class
// histogram of the pitched notes (bass weighted 2x). KeyEvidence::NotesAndFinalChord (the historical default) also
// multiplies the bin of the composition's last chord root by 1.25 (cadential emphasis), so it partly reads the
// declared chord map. KeyEvidence::NotesOnly ignores the chord map and estimates the realised key from notes alone;
// adherence and diagnostics that compare a declared key against the realised one use NotesOnly.
// MG-736: a wrapper over analysis::estimateKeyWith (midigenesis/analysis/key_estimate.h; NotesAndFinalChord ->
// KeyMode::Shipped, NotesOnly -> KeyMode::NotesOnly, default options) returning its legacy fields, bit-identical to
// the estimator before MG-736. New checks read the module's D7 `key` instead.
enum class KeyEvidence { NotesAndFinalChord, NotesOnly };
struct KeyEstimate { KeySignature key; double correlation; };
KeyEstimate estimateKey(const Composition& c, KeyEvidence evidence = KeyEvidence::NotesAndFinalChord);

// ---------------- MG-084 prompt adherence ----------------
struct AdherenceItem {
    std::string constraint; std::string requested; std::string actual; bool hard; bool satisfied;
    std::string reason{};  // MG-3743: why an item is unmet when the fields alone do not say it; written only when non-empty
    bool judged = true;    // MG-4920: false = the check can't judge this ask; then satisfied is false and it counts nowhere
};
struct AdherenceReport { std::vector<AdherenceItem> items; double score = 0.0; bool hardViolations = false; };
AdherenceReport promptAdherence(const ai::ConstraintSet& requested, const Composition& c);

// ---------------- MG-085 originality ----------------
struct Fingerprint { std::vector<std::uint64_t> grams; std::string source; };
struct ReferenceCorpus {
    std::vector<Fingerprint> items;
    Status add(const std::string& source, const std::string& provenance, const std::vector<Note>& melody);  // refuses unapproved provenance
};
Fingerprint fingerprint(const std::vector<Note>& melody, int n = 6, const std::string& source = "");
struct OriginalityMatch { std::string source; std::string track; double overlap; };
struct OriginalityReport { std::vector<OriginalityMatch> matches; double maxOverlap = 0.0; bool flagged = false; std::string disclaimer; };
OriginalityReport screenOriginality(const Composition& c, const ReferenceCorpus& corpus, double flagThreshold = 0.35);

// ---------------- MG-086 composite ----------------
// MG-634: `basis` is "authored" (written for the genre), "derived:<authored profile>" or "neutral" (common weights only).
// MG-3683: a banded profile (industrial-v2) also has per-term tolerances and scales; every built-in profile leaves them
// empty, so its scoring is unchanged. version is empty for built-in profiles (reported as "<name>-v1"); sha256 is the
// resource file's sha256 (LF form, as the manifest records it) for a profile loaded from a resource.
struct WeightProfile {
    std::string name;
    std::map<std::string, double> weights;
    std::map<std::string, double> targets;
    std::string basis = "authored";
    std::map<std::string, double> tolerances;
    std::map<std::string, double> scales;
    std::string version;
    std::string sha256;
    // MG-3706: a range profile (mg.range_profile/1) has one-sided terms: side "lower" or "upper", the bound (P5 or P95)
    // and the width (P75 - P25). Every other profile leaves them empty, so its scoring is unchanged.
    std::map<std::string, std::string> sides;
    std::map<std::string, double> bounds;
    std::map<std::string, double> widths;
    // MG-3706: report wording of a range profile (never scored): the genre's level (A, B or C) and, when one source holds
    // at least 85% of the genre's files, "single-source dominated: <source>".
    std::string rangeLevel;
    std::string rangeSourceNote;
};
// MG-3706: true for a range profile (one-sided terms; composite = mean over all terms, unknown terms score 0).
inline bool rangeProfile(const WeightProfile& profile) { return !profile.sides.empty(); }
// MG-3683: the per-term score of the composite. With a tolerance: clamp(1 - max(0, |v - target| - tolerance) / scale,
// 0, 1); else with a target: 1 - |v - target|; else the raw value.
double termFit(const WeightProfile& profile, const std::string& id, double value);
// MG-3683: "<name>-v1" for a built-in profile, else the profile's own version (industrial-v2).
std::string profileVersion(const WeightProfile& profile);
// MG-3683: true when any term is scored by a tolerance band.
inline bool bandedProfile(const WeightProfile& profile) { return !profile.tolerances.empty(); }
const std::vector<WeightProfile>& genreWeightProfiles();  // the authored profiles (unchanged order and values)
// MG-634: one profile per catalogued preset, in catalogue order (authored, else derived or neutral).
const std::vector<WeightProfile>& presetWeightProfiles();
// An authored profile, else the preset's profile, else "score.unknown_profile". MG-3706 (owner decisions 243/244): a
// "range-" name is returned only when MG-3707's gate record names that exact profile sha256 with verdict pass; otherwise
// range.not_gated. Every optimiser, factory, suggest, headroom and campaign path resolves its target here, so none can
// optimise against an ungated range profile; there is no override.
Result<WeightProfile> weightProfileFor(const std::string& genre);
// MG-3706: the profile for reporting-only scoring (analyze, chart analysis): a built range profile whether gated or not,
// else weightProfileFor. Never used to choose an optimisation target.
Result<WeightProfile> scoringProfileFor(const std::string& genre);
// MG-3636: profiles outside the preset catalogue (industrial); weightProfileFor finds them last.
const std::vector<WeightProfile>& extraWeightProfiles();
// MG-3636: the fixed lanes the named profile analyses as unpitched sound lanes (industrial: 07 Metal hits, 08 Big impacts).
bool unpitchedSoundLane(const std::string& weights, const std::string& trackName);
struct CompositeScore {
    double score = 0.0;            // 0..1 over known metrics only
    double coverage = 0.0;         // fraction of positive weight that was scorable
    std::vector<std::string> excluded;  // unknown metrics (not counted as zero)
    std::vector<std::pair<std::string, double>> contributions;
};
// With targets, a metric scores 1 - |value - target|; without, the raw value is used.
CompositeScore compositeScore(const std::vector<MetricResult>& metrics, const WeightProfile& profile);
// MG-3683 amendment 003 (FR-024): the banded composite anchored to the title's original O. Each positive-weight term
// known in O credits min(termFit(candidate), termFit(O)); a term known in O and unknown in the candidate credits 0 and
// keeps its weight (lost); a term unknown in O is excluded. score is the weighted mean over O's known terms and
// coverage is O's, so a candidate never scores above O, and O against itself equals compositeScore(O).
struct AnchoredComposite {
    CompositeScore candidate;            // the anchored composite (excluded = terms unknown in O)
    CompositeScore original;             // O's own composite (compositeScore)
    std::vector<std::string> capped;     // terms whose candidate fit exceeded O's (sorted)
    std::vector<std::string> lost;       // terms known in O and unknown in the candidate (sorted)
};
AnchoredComposite anchoredComposite(const std::vector<MetricResult>& candidate, const std::vector<MetricResult>& original,
                                    const WeightProfile& profile);
// MG-634, MG-895: the composite's profile choice, shared by `midigenesis analyze` and `studio analyze --composite`:
// explicit weights when given, else the profile of the preset recorded in the song, else (MG-2159) the catalogue profile
// named by the declared style (mgl.style) or declared genre (mgl.genre), else the announced default profile (note says
// why). source is "explicit", "project", "declared_style" or "default"; note is empty for explicit and project.
// Contract: specs/2159-mg-2159-performance-bench-system-interact/contracts/profile-choice.md.
struct CompositeChoice {
    std::string profile;
    std::string source;
    std::string note;
};
CompositeChoice chooseCompositeProfile(const Composition& c, const std::optional<std::string>& explicitWeights);

}  // namespace mg::analysis
