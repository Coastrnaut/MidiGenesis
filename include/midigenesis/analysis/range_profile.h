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
inline constexpr int kRangeMaxTerms = 8;
inline constexpr int kRangeMinTerms = 3;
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

struct RangeMetricStats {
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
};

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

// ---- profile ----

struct RangeBuildInput {
    std::string declarationText;
    std::string statisticsText;
    std::string screenText;
    std::string e41Sha256;
    std::string genre;
};
// The mg.range_profile/1 document text. Refusals: range.declaration_late, range.genre_ineligible, range.too_few_terms,
// range.screen_pins, range.declaration, range.statistics_field.
Result<std::string> buildRangeProfile(const RangeBuildInput& in);

// A mg.range_profile/1 document as a weight profile (weights 1, sides, bounds, widths; name and version from the
// document; sha256 of the text). score.unknown_profile naming the reason when malformed.
Result<WeightProfile> readRangeProfileDocument(std::string_view text);
// The embedded profile range-<genre> (resource analysis.profile.range-<genre>-v1); score.unknown_profile when absent.
Result<WeightProfile> embeddedRangeProfile(const std::string& name);
// "range-" names.
bool rangeProfileName(const std::string& name);

// The genre range profile used for a CHART dialect (research-lakh.md section 13): funk -> range-rnb, industrial ->
// range-electronic (Metal is descriptive only); empty for other dialects.
std::string rangeProfileForDialect(const std::string& dialect);

// Optimisation guard (MG-3707 FR-015): a range profile may be an optimisation target only when an embedded gate record
// analysis.gate.<version> (mg.range_gate/1) names exactly this profile's sha256 with verdict "pass". Other profiles are
// always allowed. Refusal: range.not_gated.
Status optimisationTargetAllowed(const WeightProfile& profile);
// The rule over a given gate record text (no embedded lookup): the same refusal when the record is absent, malformed,
// names another sha256 or does not pass.
Status optimisationTargetAllowedBy(const WeightProfile& profile, const std::optional<std::string>& gateRecordText);

}  // namespace mg::analysis
