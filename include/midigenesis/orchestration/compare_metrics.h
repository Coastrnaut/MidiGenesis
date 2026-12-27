#pragma once
// Compare metrics (MG-502). Contract: specs/502-mg-502-compare-metrics/contracts/compare-metrics.md.
// Puts 1..8 stored candidates (MG-363; record, patch and version hash-verified) side by side, by default with the base
// version of the first candidate as the reference column, and measures every chosen symbolic metric of the registry on
// every stored version: raw value with units, normalized value, the registry's confidence, unknown flag and explanation,
// the metric's direction and confidence rule, the advisory target range (style table, else the registry's neutral range)
// with the fit of each value, and the difference from the reference column when both values are known (with the lower
// of the two confidences). Localized findings are the registry's localization of a candidate version (bar, track and
// phrase slices that depart from the candidate's typical value), advisory only. Provenance names every input (record,
// task, role, provider profile, model label, mock flag, version and verified hash, base), the metric schema and registry
// size, the style and where it came from, whether the measures stored with each candidate agree with the recomputed
// ones, and a SHA-256 fingerprint of the canonical comparison. Unknown values stay unknown (never zero). The result has
// no aggregate or quality score and ranks nothing. Computing writes nothing and contacts no provider; it works on
// read-only workspaces. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/analysis/section_trajectory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kMetricComparisonSchema = "mg.metric.comparison/1";
inline constexpr std::size_t kMaxComparedCandidates = 8;
inline constexpr std::size_t kDefaultLocalizedMetrics = 3;
inline constexpr std::size_t kMaxFindingsPerMetric = 5;
inline constexpr const char* kCompareMetricsDisclaimer =
    "Measured symbolic values with their confidence. They describe measurable properties of the notes, not musical "
    "quality; no column is scored or ranked. Target ranges are advisory.";
inline constexpr const char* kRegistryNeutralRange = "registry neutral range";

struct CompareMetricsRequest {
    std::vector<std::string> candidates;  // 1..8 distinct MG-363 record hashes
    bool baseReference = true;            // the first candidate's base version is the reference column
    std::vector<std::string> metrics;     // empty = every registered symbolic metric (registry order)
    std::optional<std::string> style;     // chosen style; unset = the reference version's metadata style
    std::optional<std::vector<std::string>> localize;  // unset = up to 3 most changed known metrics; empty = none
};

struct ComparedColumn {
    std::string label;      // "base" | "candidate 1" ...
    bool base = false;
    std::string candidate;  // record hash ("" for the base column)
    std::string task, role, providerProfile, model;
    std::string servedModel;  // MG-3798: the model that answered, only when it differs from `model`
    bool mock = false;
    std::string revision;     // version id of the column's music
    std::string versionHash;  // verified envelope hash of that version
    std::string baseRevision;  // the candidate's base version (the base column: itself)
    std::optional<bool> storedMeasuresAgree;  // candidates: stored baseline measures equal the recomputed ones
};

struct ComparedValue {
    bool unknown = true;
    double raw = 0.0, value = 0.0, confidence = 0.0;
    std::string explanation;
    analysis::TargetFit fit = analysis::TargetFit::Unknown;
    std::optional<double> delta;  // value - reference value, both known; never for the reference column
    double deltaConfidence = 0.0;  // min of the two confidences when delta is set
};

struct MetricComparisonRow {
    std::string id, family, units, direction, confidenceRule;
    double targetLow = 0.0, targetHigh = 1.0;
    std::string targetSource;  // "style:<name>" | kRegistryNeutralRange
    std::vector<ComparedValue> values;  // one per column
    bool changed = false;  // some delta differs from zero
    std::string text(const std::vector<ComparedColumn>& columns) const;
};

struct LocalizedMetricFinding {
    std::size_t column = 0;  // index into MetricComparison::columns (candidate columns only)
    std::string metric;
    std::string kind;   // bar | track | phrase
    std::string label;  // "bar 5", track name, "phrase 2"
    int startBar = 0, endBar = 0;  // [startBar, endBar), 0-based bars
    int track = -1;
    double value = 0.0, deviation = 0.0, confidence = 0.0;
    std::string suggestion;  // advisory; nothing is applied
    std::vector<StableId> notes;
    std::string text() const;
};

struct MetricComparison {
    std::vector<ComparedColumn> columns;  // reference first
    std::vector<MetricComparisonRow> rows;
    std::vector<std::string> localizedMetrics;
    std::vector<LocalizedMetricFinding> findings;  // column, metric order, then rank
    std::string style;        // "" = none
    std::string styleSource;  // chosen | song metadata | none
    std::string metricSchema;
    std::size_t registeredMetrics = 0;
    bool basesDiffer = false;
    std::string disclaimer;
    std::string fingerprint;  // SHA-256 hex of toJson() without the fingerprint member
    Json toJson() const;
    std::string text() const;
};

// Errors: orch.compare.count, orch.compare.duplicate, orch.compare.metric, orch.compare.base, cand.*, ws.blob.*,
// ws.service.*, ws.store.*. Writes nothing.
Result<MetricComparison> compareCandidateMetrics(ws::WorkspaceService& song, const CompareMetricsRequest& request);
// MG-2630: the comparison rests on one realisation per column (analysis::singleSampleStatement(columns)). Kept apart
// from MetricComparison, so its JSON and its fingerprint stay as they are.
analysis::ComparisonSample comparisonSample(const MetricComparison& c);

// MG-1385 section values of a finished comparison. They are kept apart from MetricComparison, so its JSON and its
// fingerprint stay as they are.
inline constexpr std::size_t kMaxSectionMetrics = 8;
inline constexpr const char* kNoSuchSection = "this version has no such section";

struct SectionRef {
    std::string name;
    int startBar = 0;  // 0-based
    int bars = 0;
    std::string text() const;  // "Chorus, bars 5-8"
    bool operator==(const SectionRef&) const = default;
};

// Every symbolic metric of every section of every compared column, measured once.
struct SectionMeasures {
    std::vector<SectionRef> sections;  // of all columns, matched by name, first bar and length; in song order
    // [column][section] -> metric id -> value; an empty map = the column has no such section
    std::vector<std::vector<std::map<std::string, analysis::SectionValue>>> values;
};

struct SectionLine {
    std::string metric, units;
    std::size_t column = 0;                      // index into MetricComparison::columns
    std::vector<analysis::SectionValue> values;  // one per section
};

struct SectionLines {
    std::vector<SectionRef> sections;
    std::vector<SectionLine> lines;  // metric order, then column order
    std::size_t leftOut = 0;         // metrics beyond kMaxSectionMetrics
};

// Reads the versions of `comparison` again. Errors: cand.*, ws.blob.*, ws.service.*. Writes nothing.
Result<SectionMeasures> measureSections(ws::WorkspaceService& song, const MetricComparison& comparison);
// Errors: orch.compare.metric (not a registered symbolic metric).
Result<SectionLines> sectionLines(const SectionMeasures& measures, const std::vector<std::string>& metrics);
// "0.42 ratio" | "unmeasured (no notes in this section)"
std::string sectionValueText(const analysis::SectionValue& value, const std::string& units);

}  // namespace mg::orch
