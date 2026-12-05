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

}  // namespace mg::analysis
