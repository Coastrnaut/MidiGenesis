#pragma once
// MG-3706: cross-genre range profiles from human-song ranges (research-lakh.md sections 3, 4 and 12; spec
// specs/3706-mg-3706-cross-genre-chart-profile). Each term is one-sided: a lower term scores 1 at or above the genre's
// fitting-fold P5 and falls linearly to 0 over one width (P75 - P25) below it; an upper term scores 1 at or below P95
// and falls to 0 over one width above it. A value nearer the median never scores higher than another value on the good
// side, so the profile rewards no move toward the typical value. The composite is the mean over all terms; an unknown
// term scores 0 and is listed. Range profiles are diagnostics ("outside the human range of transcriptions in this genre;
// not a quality measure") and are never an optimisation target until MG-3707's gate record passes (range.not_gated).
//
// This unit holds: the declaration (research's side file converted to mg.range_declaration/1), the statistics reader
// (MG-3705's mg.lakh.genre_statistics v1, rotation 0 = fitting folds 1-4), the section 12 order and the Spearman
// clusters, the aggregate screen rules, the profile builder and reader (mg.range_profile/1) and the optimisation guard.
// Qt-free, network-free, deterministic; reads only the text it is given and the embedded resources.
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::analysis {

inline constexpr const char* kRangeDeclarationSchema = "mg.range_declaration/1";
inline constexpr const char* kRangeScreenSchema = "mg.range_screen/1";
inline constexpr const char* kRangeProfileSchema = "mg.range_profile/1";
inline constexpr const char* kRangeGateSchema = "mg.range_gate/1";
inline constexpr const char* kRangeDeclarationResourceId = "analysis.range.declaration-v1";
inline constexpr const char* kLakhStatisticsSchema = "mg.lakh.genre_statistics";
inline constexpr const char* kRangeDisclaimer = "outside the human range of transcriptions in this genre; not a quality measure";
inline constexpr const char* kRangeRulesSha256 = "4478ee85f546857cac1aff453ad07ec7f602c4f42c8c50c44d925c0f412d1c91";
// research-lakh.md with its amendments, pinned by every profile and gate record; the frozen part (sections 1-9) keeps
// kRangeRulesSha256. Now through amendment 19 (a genre whose top-3 artist share is above 1/3 is descriptive; MG-3705
// applies it and the builder refuses descriptive genres); was f631e2c2... (amendment 10) and 0601864f... (amendment 16).
inline constexpr const char* kRangeAmendedRulesSha256 = "c9cba21ec4da3268f186ab5014055cd8c6053c418d2bd7dcd4e4d6edc3209f4a";
// The profile version suffix when none is given (research's amendment sets it; a parameter, never a literal elsewhere).
inline constexpr const char* kRangeDefaultVersion = "";  // amendment 14: no suffix (one CHART, the latest lock)
// Amendment 11 (research-lakh.md sha256 dc52aa88..., owner: "let v4 start once the gaming check passes").
inline constexpr const char* kRangeAmendment11Sha256 = "dc52aa8815d084bcba90f41d0c3893df0bf103871bbffdff53c5eb0fd1899a8f";
// Amendment 14 (research-lakh.md, owner: one CHART, always the latest): names range-<genre> and analysis.gate.range-<genre>
// with no version suffix; each lock records the profile sha256 and its date; a new profile replaces the old one only after
// its own section 9 pass; reports name a profile by lock date and sha prefix, never as "current".
inline constexpr const char* kRangeAmendment14Sha256 = "54efe3f81fc0fe124c2edb0b0ba245791d8459eb405d5a767f486b7ba18ed135";
inline constexpr const char* kRangeUnvalidatedLabel = "distance to the range profile, a score not yet validated against listening";
inline constexpr const char* kRangeNotGatedNote =
    "report only: this range profile is not gated until MG-3707 records it, and it is never an optimisation target";
inline constexpr int kRangeMaxTerms = 8;
inline constexpr int kRangeMinTerms = 3;
// Amendment 15 (decision 257, "Build both, 8 first"; research-lakh.md sha256 9332173b...): a candidate profile
// range-<genre>-c16 continues the same section 12 round robin past term 8 up to 16 (its first 8 terms equal the
// primary's). It is gated in the same section 9 run as a second profile, is never an optimisation target and never
// becomes the lock by itself: adoption (section 9 pass and listening session 1 beating the baselines with agreement at
// least the 8-term point estimate) is an owner step that builds it as the next range-<genre> lock.
inline constexpr int kRangeCandidateTerms = 16;
inline constexpr const char* kRangeAmendment15Sha256 = "9332173b15b526e93c08cbcfcb82e39f24749da311ef66472a20ad2fbf29702c";
inline constexpr const char* kRangeDiagnosticLabel = "unscored diagnostic";
// Amendment 16 (decision 259, research-lakh.md sha256 0601864f...): industrial has a descriptive-only reference range;
// industrial charts are scored against range-metal. No range-industrial profile is ever built, selected or gated.
inline constexpr const char* kRangeAmendment16Sha256 = "0601864fa541a0828822a21b677adea01d11cc3aa73b4c7f1702bd7bdc73e436";
inline constexpr const char* kIndustrialReferenceLabel = "industrial reference, few artists, descriptive";
bool rangeIndustrialName(const std::string& name);
// The industrial reference block of a MG-3705 statistics file ("industrial_reference": label, n, n_artists,
// top3_artist_share, by_source, stats {metric: {n_known, p5, p5_ci, p50, p50_ci, p95, p95_ci}}) beside a range report:
// for each screened metric of `diagnostics` (the profile's one-sided list) that the block holds, the song's value, the
// reference P5/P50/P95 and the one-sided flag, labelled kIndustrialReferenceLabel. Reported only: never scored, gated or
// used to choose a profile or cap; shown only when asked for (hidden by default, amendment 16). Null when the file has
// no block; range.statistics_field when the file is not a statistics document.
Result<Json> rangeIndustrialReference(const Json& metrics, const std::string& statisticsText, const Json& diagnostics);
inline constexpr double kRangeClusterRho = 0.8;

// ---- declaration ----

// The six families of research-lakh.md section 12 (amendment 3), in round-robin order.
const std::vector<std::string>& rangeFamilies();
// The family of a metric id by its prefix (section 12): form, groove, development, texture, tension_harmony, melody;
// "other" for an id no rule names.
std::string rangeFamilyOf(const std::string& metric);

struct DeclaredTerm {
    std::string metric;
    std::string side;    // lower | upper
    std::string reason;
    std::string family;
    int position = 0;    // 1-based row position among the terms
};

struct RangeDeclaration {
    std::string version;
    std::string declaredUtc;
    std::vector<DeclaredTerm> terms;                 // sides-file row order
    std::vector<std::pair<std::string, std::string>> notTerms;  // (metric, excluded|none), row order
    std::string sha256;                              // of the document text
};

// Research's side file (metric_id, side, reason; side low|high|excluded|none) to the declaration document text
// (canonical JSON, two-space indent, final newline). Refused (range.declaration) when the file's sha256 differs from
// `expectedSha256`, a metric repeats, a side is unknown or a reason is empty.
Result<std::string> convertSidesTable(std::string_view tsv, const std::string& expectedSha256, const std::string& sourcePath,
                                      const std::string& sourceCommit, const std::string& declaredUtc);
Result<RangeDeclaration> readRangeDeclaration(std::string_view text);
// The embedded declaration (analysis.range.declaration-v1); range.declaration when the build carries none.
Result<RangeDeclaration> embeddedRangeDeclaration();

// ---- order and clusters (section 12, FR-010) ----

// Rounds over the families in rangeFamilies() order, each round taking the next metric of each family in declaration
// order, skipping empty families. Metrics of family "other" follow in declaration order.
std::vector<std::string> sectionTwelveOrder(const std::vector<DeclaredTerm>& terms);
// Connected components of |rho| > 0.8 among `survivors`; keeps, per component, the metric earliest in `order`. A pair
// absent from `spearman` (key "a|b", a < b) or null counts as no edge and is added to `missingPairs`. Returns the kept
// metrics in `order`.
std::vector<std::string> clusterWinners(const std::vector<std::string>& order, const std::vector<std::string>& survivors,
                                        const std::map<std::string, std::optional<double>>& spearman,
                                        std::vector<std::string>* missingPairs = nullptr);

// ---- statistics (MG-3705 contract, rotation 0) ----

// One source's own distribution of a metric (descriptive, research-datasets.md): reported beside the pooled bound, never
// used in scoring.
struct RangeSourceStats {
    long long nKnown = 0;
    std::optional<double> p5, p95;
};

struct RangeMetricStats {
    std::map<std::string, RangeSourceStats> bySource;  // rotation 0 "by_source" when the file has it
    long long nKnown = 0;
    double unknownShare = 0.0;
    std::optional<double> modeShare;
    std::optional<std::string> leadRule;
    std::optional<double> p5, p25, p50, p75, p95;
    std::optional<std::pair<double, double>> p5Ci, p95Ci;
};

struct RangeGenreStats {
    std::string genre;
    std::string tier;
    bool eligible = false;
    std::string quantileRule;
    std::string computedUtc;
    long long nFit = 0;
    std::optional<double> leadMedianPitchP50;
    std::map<std::string, std::optional<double>> spearman;
    std::map<std::string, RangeMetricStats> metrics;  // rotation 0 (fit folds 1-4)
    Json attribution;
    std::string sha256;  // of the statistics file text
    std::map<std::string, long long> nBySource;  // optional "n_by_source" (file counts per source)
    // Optional MG-3705 "single_source_dominated" (amendment 19): the dominating source's name, or null. When the file
    // carries the field it decides the label; without it the label is computed from n_by_source.
    std::optional<std::optional<std::string>> singleSourceDominated;
};
// Report wording only (never scored or gated): "single-source dominated: <source>" when one source holds at least 85%
// of the genre's files (GigaMIDI, Lakh), else empty.
std::string rangeSourceDominance(const std::map<std::string, long long>& nBySource);

// One genre of the statistics file. Refusals: range.statistics_field naming genre, metric and field for a missing field;
// range.genre_unknown for a genre the file does not hold.
Result<RangeGenreStats> readGenreStatistics(std::string_view text, const std::string& genre);

// ---- screen (aggregate rules) ----

// S1/S8/S9 from the E-41 card results (midigenesis.r6.metric_card_results.v1): "fail" names the first failing rule.
// S1: the fixed exclusion list or E-41 time_shift "fails"; S8: velocity_scale absent or not "holds"; S9: transpose and
// tempo_scale must be "holds".
struct RuleOutcome {
    std::string rule;    // S1..S9
    std::string result;  // pass | fail | n/a
    std::string why;
};
std::vector<RuleOutcome> rangeE41Rules(const std::string& metric, const Json& e41);
// S2 (unknown share <= 10%) and S3 (IQR > 0, mode share <= 80%) from the genre statistics.
std::vector<RuleOutcome> rangeDistributionRules(const std::string& metric, const RangeGenreStats& stats);
// S7: a lead-lane metric (melody.*, song.melody_*) needs lead_rule mg3706-highest-median-30pct-v1; metrics that need a
// chord map, sections, a labelled chorus or planned energy/tension fail.
RuleOutcome rangeChartOnlyRule(const std::string& metric, const RangeGenreStats& stats);

// A MG-3703 metrics table (`studio metrics batch`), read by row sha256: the value per metric, nullopt when unknown or
// not scored. Refusal studio.validation.list when the header is not a metrics batch header.
struct MetricsTable {
    std::vector<std::string> metrics;                                         // column order
    std::map<std::string, std::vector<std::optional<double>>> bySha;         // row sha256 -> values (column order)
    std::optional<double> value(const std::string& sha, const std::string& metric) const;
    bool has(const std::string& sha) const { return bySha.count(sha) > 0; }
    std::map<std::string, std::size_t> column;
};
Result<MetricsTable> readMetricsTable(std::string_view text);

// variants.tsv rows (edit_operators.h).
struct VariantListRow {
    std::string source, op, variant, status;
    int seed = 0;
    bool eligible = false;
};
Result<std::vector<VariantListRow>> readVariantsList(std::string_view text);

struct ScreenSet {
    std::string name;  // funk | lakh0
    MetricsTable scored;
    std::vector<VariantListRow> variants;
    std::string scoredSha256, variantsSha256;
};

// S5 (FR-009) for one metric and side over every set and seed. Per (set, seed): the original is the C0 variant of the
// same seed; the C0 noise floor is the largest |C0 - source| over the sources the scored table also holds (at least
// 1e-6); a move is |variant - original| above the floor or an unknown variant of a known original (moved, never toward
// the good side). Fail when a destructive operator (C1, C2, C5, C7, C8) moves it toward the good side on more than 5%
// of eligible files, C3, C4 or C9 move it on any eligible file, or C6 moves it on more than 5%. Denominators: eligible
// variants whose original is known. `firstFailure` = {rule, set, seed, operator, count, denominator, share} or null;
// `floors` = {set: {seed: floor}}.
struct RobustnessResult {
    RuleOutcome outcome;
    Json firstFailure;
    Json floors;
};
RobustnessResult rangeEditRobustness(const std::string& metric, const std::string& side, const std::vector<ScreenSet>& sets);
// S4 (FR-008): two scored runs of the same files must agree on the metric for every file both hold.
RuleOutcome rangeDeterminism(const std::string& metric, const MetricsTable& run1, const MetricsTable& run2);

struct ScreenInput {
    std::string declarationText, statisticsText, e41Text, genre;
    std::vector<ScreenSet> sets;
    MetricsTable determinism1, determinism2;
    std::string determinismSha256;  // sha256 of the two runs' texts joined
    // Prototype (lead request 2026-12-18): S4 and S5 are "not_run" (no determinism or variant tables yet); the record
    // and every profile built from it carry "prototype": true and can never be locked (range.prototype).
    bool prototype = false;
};
// The mg.range_screen/1 record text (aggregate only).
Result<std::string> rangeScreenRecord(const ScreenInput& in);

// ---- profile ----

struct RangeBuildInput {
    std::string declarationText;
    std::string statisticsText;
    std::string screenText;
    std::string e41Sha256;
    std::string genre;
    std::string version = kRangeDefaultVersion;  // the profile is range-<genre>, or range-<genre>-<version> when set
    int termCap = kRangeMaxTerms;  // 8: the primary range-<genre>; 16: the candidate range-<genre>-c16 (amendment 15)
    bool adopt = false;  // owner adoption step: a cap-16 build named range-<genre> (the next lock), never automatic
};
// The mg.range_profile/1 document text. Refusals: range.declaration_late, range.genre_ineligible, range.too_few_terms,
// range.screen_pins, range.declaration, range.statistics_field.
Result<std::string> buildRangeProfile(const RangeBuildInput& in);
// True for a candidate profile name (range-<genre>-c<N>): never an optimisation target (range.candidate_not_target).
bool rangeCandidateName(const std::string& name);

// A mg.range_profile/1 document as a weight profile (weights 1, sides, bounds, widths; name and version from the
// document; sha256 of the text). score.unknown_profile naming the reason when malformed.
Result<WeightProfile> readRangeProfileDocument(std::string_view text);
// The manifest id of a range profile name: analysis.profile.<name> (with kRangeDefaultVersion appended when it is set).
std::string rangeProfileResourceId(const std::string& name);
// The embedded profile (rangeProfileResourceId); score.unknown_profile when absent.
Result<WeightProfile> embeddedRangeProfile(const std::string& name);
// Owner decision 243 (research ruling: label only, no rule change): "owner-suspect (decision 243)" for
// melody.motif_recurrence, harmony.scale_alignment and harmony.chromaticism, else empty. The builder writes it as a term's
// "tag"; the reader and the scoring ignore it.
std::string rangeOwnerSuspectTag(const std::string& metric);
// "range-" names.
bool rangeProfileName(const std::string& name);

// The genre range profile used for a CHART dialect (research-lakh.md sections 13 and 22): funk -> range-rnb-<version>;
// industrial -> range-metal-<version> when that profile is built (Metal reached 200 files), else range-electronic-<version>;
// empty for other dialects.
std::string rangeProfileForDialect(const std::string& dialect, const std::string& version = kRangeDefaultVersion);

// The reporting-only range report of a chart or song (FR-016, FR-024): every term (metric, side, bound, width, value or
// null, unknown, score, tag) and the terms out of bounds (a known value on the bad side of its bound: metric, value,
// side, bound, tag), the composite, version, sha256, `gated` and, unless gated, kRangeNotGatedNote. `metrics` is an
// analysis report's metrics object (id -> number or "unknown").
struct RangeGateState;
// `diagnostics` (amendment 15 rule 5): the profile document's "diagnostics" array; each screened metric gets a flag
// "below P5", "inside" or "above P95" on its one side (or "unknown"), labelled kRangeDiagnosticLabel. The flags are
// reported only: never scored, never targeted, never used to choose between profiles.
Json rangeTermReport(const Json& metrics, const WeightProfile& profile, const RangeGateState& gate, const Json& diagnostics = Json());
// The "diagnostics" array of the embedded document of this profile (matched by sha256); null when not embedded.
Json rangeProfileDiagnostics(const WeightProfile& profile);

// The gate record of a range profile (MG-3707, mg.range_gate/1, embedded as analysis.gate.<version>), amendment 11:
//  - gated: the record names exactly this profile's sha256 and its section 9 C0-C10 verdict is "pass";
//  - agreement: the record's listening-agreement field, "not run", "pass" or "fail" (empty when there is no valid record).
// A record without a valid agreement field is not valid (not gated).
struct RangeGateState {
    bool gated = false;
    std::string agreement;
    std::string why;  // why not gated, when not
    std::string lockedUtc;  // the lock date of a gated record
    // Every output from a range profile carries kRangeUnvalidatedLabel unless agreement is "pass".
    bool labelled() const { return agreement != "pass"; }
};
RangeGateState rangeGateStateBy(const WeightProfile& profile, const std::optional<std::string>& gateRecordText);
RangeGateState rangeGateState(const WeightProfile& profile);
// How a report names a profile (amendment 14): "<name> locked <date> sha256 <first 12>" or "<name> unlocked sha256 <12>".
std::string rangeProfileLabel(const WeightProfile& profile, const RangeGateState& gate);

// The gate record resource analysis.gate.<name> holds one mg.range_gate/1 record or {"schema": "mg.range_gate/1",
// "records": [...]} in lock order. Each record names profile_sha256, verdict, agreement, locked_utc and optionally
// profile_resource (the embedded profile document it locks; default analysis.profile.<name>). The latest lock of a name is
// the last record with verdict "pass" whose profile document is embedded with exactly that sha256 (amendment 14: a new
// profile replaces the old one only after its own pass). No lock: range.not_gated; the latest lock's agreement "fail":
// range.agreement_failed (never a silent fall back to an older lock).
Result<WeightProfile> rangeLatestLockedBy(const std::string& name, const std::optional<std::string>& gateText,
                                          const std::map<std::string, std::string>& documents);
Result<WeightProfile> rangeLatestLocked(const std::string& name);
// Amendment 15 rule 4: running work keeps its lock. The lock of `name` whose record names exactly `sha256` with a pass
// (even when a later lock replaced it); range.not_gated when there is none.
Result<WeightProfile> rangeLockedBySha256By(const std::string& name, const std::string& sha256, const std::optional<std::string>& gateText,
                                            const std::map<std::string, std::string>& documents);
Result<WeightProfile> rangeLockedBySha256(const std::string& name, const std::string& sha256);
// The profile a report reads: the latest lock, else the embedded document analysis.profile.<name> (reporting only).
Result<WeightProfile> rangeReportProfile(const std::string& name);

// Optimisation guard (MG-3707 FR-015, amendment 11): a range profile may be an optimisation target only when its gate
// state is gated (range.not_gated otherwise) and its agreement is not "fail" (range.agreement_failed, until a new owner
// decision). Other profiles are always allowed. There is no override.
Status optimisationTargetAllowed(const WeightProfile& profile);
Status optimisationTargetAllowedBy(const WeightProfile& profile, const std::optional<std::string>& gateRecordText);

}  // namespace mg::analysis
