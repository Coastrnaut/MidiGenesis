#pragma once
// MG-667 (R6-005): the one registry-wide metric report engine and the seed-variance aggregation. Every host that reports
// the whole metric registry (legacy `midigenesis analyze --all`, `studio analyze seeds`, later R6-069 `studio analyze
// --all`) takes its values from registryReport(); no host calls computeAllMetrics directly (core.r6_registry_report scans
// src/cli, src/cli_ws and src/mcp). Values are diagnostics, never quality judgements; an unknown value is never 0.
// Contract: docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md. Qt-free, no I/O.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::analysis {

inline constexpr const char* kRegistryReportSchema = "mg.registry_report.v1";
inline constexpr const char* kAnalyzeSeedsSchema = "mg.analyze_seeds.v1";
inline constexpr int kMaxSeedVarianceN = 100;

struct RegistryReportEntry {
    std::string id;
    std::string family;
    std::string kind;  // kindName(spec.kind)
};

struct RegistryReport {
    std::size_t registrySize = 0;             // metricCount() at evaluation time
    std::vector<RegistryReportEntry> entries; // registry order, one per registered metric
    std::vector<MetricValue> values;          // same order; exactly computeAllMetrics(c)
    std::size_t count() const { return values.size(); }
};

// Evaluates every registered metric of `c` (registry order).
RegistryReport registryReport(const Composition& c);
// {schema, count, registry_size, interpretation, metrics:[{id, family, kind, value|null, raw|null, units, confidence,
// unknown, explanation}]}; value and raw are null for unknown metrics.
Json registryReportToJson(const RegistryReport& r);

struct BootstrapSettings {
    std::uint64_t seed = 20261203;
    int resamples = 10000;
    double level = 0.95;
};

struct SeedMetricStats {
    std::string id, family, kind;
    std::size_t known = 0;
    std::size_t unknown = 0;
    std::optional<double> mean;    // known >= 1
    std::optional<double> sd;      // sample SD (n - 1), known >= 2
    std::optional<double> ciLow;   // percentile bootstrap of the mean (quantile type 7), known >= 2
    std::optional<double> ciHigh;
};

// Statistics over the known values (nullopt or non-finite entries count as unknown).
SeedMetricStats summarizeSeedValues(const std::vector<std::optional<double>>& values, const BootstrapSettings& settings = {});

struct SeedRealisation {
    Composition score;
    std::string scoreHash;
};
using SeedRealise = std::function<Result<SeedRealisation>(std::uint64_t seed)>;

struct SeedVariance {
    std::vector<std::uint64_t> seeds;
    std::vector<std::string> scoreHashes;  // per seed
    BootstrapSettings bootstrap;
    std::size_t registrySize = 0;
    std::vector<SeedMetricStats> metrics;  // registry order
};

// Realises seeds 1..n (1 <= n <= kMaxSeedVarianceN, else analysis.seeds.n) and aggregates registryReport() per metric over
// the normalized value. A realisation error is returned unchanged; there is never a partial result.
Result<SeedVariance> seedVariance(const SeedRealise& realise, int n, const BootstrapSettings& settings = {});
// {schema, interpretation, seeds, realisations:[{seed, score_hash}], bootstrap, registry_size, metric_count,
// metrics:[{id, family, kind, known, unknown, unknown_all, mean, sd, ci_low, ci_high}]} (absent statistics are null).
Json seedVarianceToJson(const SeedVariance& v);

// ---------------- MG-2630: seed-aware comparison of two plans and the sample statement ----------------
// Contract: specs/2630-mg-2630-extends-mg-667-registry-wide-metric-report-engine-and-seed-v/contracts/seed-compare-and-leaps.md.
inline constexpr const char* kSeedComparisonSchema = "mg.analyze_seeds.compare.v1";

struct SeedComparisonRow {
    std::string id, family, kind;
    SeedMetricStats a, b;               // each side exactly as summarizeSeedValues
    std::optional<double> difference;   // b.mean - a.mean when both means exist
    std::optional<double> differenceLow, differenceHigh;  // when both sides have known >= 2
};

struct SeedComparison {
    std::vector<std::uint64_t> seeds;
    std::vector<std::string> hashesA, hashesB;  // per seed
    BootstrapSettings bootstrap;
    std::size_t registrySize = 0;
    std::string fileA, shaA, fileB, shaB;  // filled by the host (file name only, never a directory)
    std::vector<SeedComparisonRow> rows;   // registry order
};

// Realises seeds 1..n with both functions (n in 1..kMaxSeedVarianceN, else analysis.seeds.n) and compares them per
// metric. The difference interval is a percentile bootstrap of the difference of means: one RandomStream(settings.seed)
// per metric; each resample draws |A| values from A, then |B| from B (independent resampling); quantile type 7. A
// failing realisation on either side returns its error; there is never a partial result. seedVariance is unchanged.
Result<SeedComparison> seedComparison(const SeedRealise& a, const SeedRealise& b, int n, const BootstrapSettings& settings = {});
// The comparison of one metric's values per seed (nullopt or non-finite = unknown); id, family and kind are left empty.
SeedComparisonRow compareSeedValues(const std::vector<std::optional<double>>& a, const std::vector<std::optional<double>>& b,
                                    const BootstrapSettings& settings = {});

// How many samples a comparison report rests on: one count per column, whether a seed spread and an interval are shown.
struct ComparisonSample {
    std::vector<int> perSide;
    bool seedSpread = false;
    bool interval = false;
    std::string note;
};
// perSide all 1, both flags false, note "one sample per side: no seed spread or interval; use studio analyze
// seeds-compare for seed-aware comparison".
ComparisonSample singleSampleStatement(std::size_t columns);
Json comparisonSampleToJson(const ComparisonSample& s);  // {per_side, seed_spread, interval, note}
// {schema, interpretation, spec: {file, sha256}, against: {file, sha256}, seeds, realisations: {spec, against},
//  bootstrap, registry_size, metric_count, sample, metrics: [{id, family, kind, evidence_status, spec: {known, unknown,
//  mean, sd, ci_low, ci_high}, against: {...}, difference, difference_low, difference_high, unknown_any}]}; absent
//  numbers are null, never 0.
Json seedComparisonToJson(const SeedComparison& c);

}  // namespace mg::analysis
