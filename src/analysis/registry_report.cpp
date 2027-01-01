// MG-667 (R6-005): the one registry-wide metric report engine and the seed-variance aggregation. Qt-free, no I/O.
// Contract: docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md.
#include "midigenesis/analysis/registry_report.h"

#include <algorithm>
#include <cmath>

#include "midigenesis/analysis/paired_stats.h"
#include "midigenesis/core/random.h"

namespace mg::analysis {

namespace {

Json numberOrNull(const std::optional<double>& v) {
    return v && std::isfinite(*v) ? Json(*v) : Json();
}

// The registry values of each realisation per metric (nullopt when unknown), registry order.
std::vector<std::vector<std::optional<double>>> valuesPerMetric(const std::vector<RegistryReport>& reports) {
    const auto& reg = metricRegistry();
    std::vector<std::vector<std::optional<double>>> out(reg.size());
    for (std::size_t m = 0; m < reg.size(); ++m) {
        out[m].reserve(reports.size());
        for (const auto& rep : reports) {
            if (m < rep.values.size() && rep.values[m].id == reg[m].id && !rep.values[m].unknown)
                out[m].emplace_back(rep.values[m].value);
            else
                out[m].emplace_back(std::nullopt);
        }
    }
    return out;
}

std::vector<double> knownOf(const std::vector<std::optional<double>>& v) {
    std::vector<double> out;
    for (const auto& x : v)
        if (x && std::isfinite(*x)) out.push_back(*x);
    return out;
}

Json sideJson(const SeedMetricStats& s) {
    Json e = Json::object();
    e["known"] = Json(static_cast<std::uint64_t>(s.known));
    e["unknown"] = Json(static_cast<std::uint64_t>(s.unknown));
    e["mean"] = numberOrNull(s.mean);
    e["sd"] = numberOrNull(s.sd);
    e["ci_low"] = numberOrNull(s.ciLow);
    e["ci_high"] = numberOrNull(s.ciHigh);
    return e;
}

Json realisationsJson(const std::vector<std::uint64_t>& seeds, const std::vector<std::string>& hashes) {
    Json reals = Json::array();
    for (std::size_t i = 0; i < seeds.size(); ++i) {
        Json r = Json::object();
        r["seed"] = Json(seeds[i]);
        r["score_hash"] = i < hashes.size() ? hashes[i] : std::string();
        reals.push(std::move(r));
    }
    return reals;
}

}  // namespace

RegistryReport registryReport(const Composition& c) {
    RegistryReport r;
    r.registrySize = metricCount();
    r.values = computeAllMetrics(c);  // the only host-facing caller (core.r6_registry_report scans the hosts)
    r.entries.reserve(r.values.size());
    for (const auto& v : r.values) {
        const MetricSpec* s = findMetricSpec(v.id);
        r.entries.push_back({v.id, s ? s->family : std::string(), s ? kindName(s->kind) : std::string()});
    }
    return r;
}

Json registryReportToJson(const RegistryReport& r) {
    Json j = Json::object();
    j["schema"] = kRegistryReportSchema;
    j["interpretation"] = kMetricInterpretation;
    j["count"] = Json(static_cast<std::uint64_t>(r.count()));
    j["registry_size"] = Json(static_cast<std::uint64_t>(r.registrySize));
    Json ms = Json::array();
    for (std::size_t i = 0; i < r.values.size(); ++i) {
        const auto& v = r.values[i];
        const bool known = !v.unknown && std::isfinite(v.value);
        Json e = Json::object();
        e["id"] = v.id;
        e["family"] = i < r.entries.size() ? r.entries[i].family : std::string();
        e["kind"] = i < r.entries.size() ? r.entries[i].kind : std::string();
        e["value"] = known ? Json(v.value) : Json();
        e["raw"] = known && std::isfinite(v.raw) ? Json(v.raw) : Json();
        e["units"] = v.units;
        e["confidence"] = std::isfinite(v.confidence) ? Json(v.confidence) : Json();
        e["unknown"] = !known;
        e["explanation"] = v.explanation;
        ms.push(std::move(e));
    }
    j["metrics"] = ms;
    return j;
}

SeedMetricStats summarizeSeedValues(const std::vector<std::optional<double>>& values, const BootstrapSettings& settings) {
    SeedMetricStats s;
    std::vector<double> known;
    for (const auto& v : values) {
        if (v && std::isfinite(*v))
            known.push_back(*v);
        else
            ++s.unknown;
    }
    s.known = known.size();
    if (known.empty()) return s;
    double sum = 0.0;
    for (double x : known) sum += x;
    const double mean = sum / static_cast<double>(known.size());
    s.mean = mean;
    if (known.size() < 2) return s;
    double ss = 0.0;
    for (double x : known) ss += (x - mean) * (x - mean);
    s.sd = std::sqrt(ss / static_cast<double>(known.size() - 1));
    // Percentile bootstrap of the mean: a fresh stream per metric so each interval is reproducible on its own.
    RandomStream rng(settings.seed);
    const int last = static_cast<int>(known.size()) - 1;
    std::vector<double> means;
    means.reserve(static_cast<std::size_t>(std::max(settings.resamples, 0)));
    for (int k = 0; k < settings.resamples; ++k) {
        double t = 0.0;
        for (std::size_t i = 0; i < known.size(); ++i) t += known[static_cast<std::size_t>(rng.range(0, last))];
        means.push_back(t / static_cast<double>(known.size()));
    }
    if (means.empty()) {
        s.ciLow = s.ciHigh = mean;
        return s;
    }
    const double tail = (1.0 - settings.level) / 2.0;
    s.ciLow = stats::quantile7(means, tail);
    s.ciHigh = stats::quantile7(means, 1.0 - tail);
    return s;
}

Result<SeedVariance> seedVariance(const SeedRealise& realise, int n, const BootstrapSettings& settings) {
    if (n < 1 || n > kMaxSeedVarianceN)
        return Result<SeedVariance>::fail("analysis.seeds.n", "the number of seeds must be from 1 to " + std::to_string(kMaxSeedVarianceN) +
                                                                  " (got " + std::to_string(n) + ")");
    if (!realise) return Result<SeedVariance>::fail("analysis.seeds.realise", "no realisation function was given");
    SeedVariance out;
    out.bootstrap = settings;
    out.registrySize = metricCount();
    std::vector<RegistryReport> reports;
    reports.reserve(static_cast<std::size_t>(n));
    for (int i = 1; i <= n; ++i) {
        const auto seed = static_cast<std::uint64_t>(i);
        auto r = realise(seed);
        if (!r.ok()) return Result<SeedVariance>(r.error());
        out.seeds.push_back(seed);
        out.scoreHashes.push_back(r->scoreHash);
        reports.push_back(registryReport(r->score));
    }
    const auto& reg = metricRegistry();
    out.metrics.reserve(reg.size());
    for (std::size_t m = 0; m < reg.size(); ++m) {
        std::vector<std::optional<double>> vals;
        vals.reserve(reports.size());
        for (const auto& rep : reports) {
            if (m < rep.values.size() && rep.values[m].id == reg[m].id && !rep.values[m].unknown)
                vals.emplace_back(rep.values[m].value);
            else
                vals.emplace_back(std::nullopt);
        }
        SeedMetricStats s = summarizeSeedValues(vals, settings);
        s.id = reg[m].id;
        s.family = reg[m].family;
        s.kind = kindName(reg[m].kind);
        out.metrics.push_back(std::move(s));
    }
    return out;
}

Result<SeedComparison> seedComparison(const SeedRealise& a, const SeedRealise& b, int n, const BootstrapSettings& settings) {
    if (n < 1 || n > kMaxSeedVarianceN)
        return Result<SeedComparison>::fail("analysis.seeds.n", "the number of seeds must be from 1 to " + std::to_string(kMaxSeedVarianceN) +
                                                                    " (got " + std::to_string(n) + ")");
    if (!a || !b) return Result<SeedComparison>::fail("analysis.seeds.realise", "no realisation function was given");
    SeedComparison out;
    out.bootstrap = settings;
    out.registrySize = metricCount();
    std::vector<RegistryReport> repA, repB;
    repA.reserve(static_cast<std::size_t>(n));
    repB.reserve(static_cast<std::size_t>(n));
    for (int i = 1; i <= n; ++i) {
        const auto seed = static_cast<std::uint64_t>(i);
        auto ra = a(seed);
        if (!ra.ok()) return Result<SeedComparison>(ra.error());
        auto rb = b(seed);
        if (!rb.ok()) return Result<SeedComparison>(rb.error());
        out.seeds.push_back(seed);
        out.hashesA.push_back(ra->scoreHash);
        out.hashesB.push_back(rb->scoreHash);
        repA.push_back(registryReport(ra->score));
        repB.push_back(registryReport(rb->score));
    }
    const auto valsA = valuesPerMetric(repA);
    const auto valsB = valuesPerMetric(repB);
    const auto& reg = metricRegistry();
    out.rows.reserve(reg.size());
    for (std::size_t m = 0; m < reg.size(); ++m) {
        SeedComparisonRow row = compareSeedValues(valsA[m], valsB[m], settings);
        row.id = reg[m].id;
        row.family = reg[m].family;
        row.kind = kindName(reg[m].kind);
        for (auto* s : {&row.a, &row.b}) {
            s->id = row.id;
            s->family = row.family;
            s->kind = row.kind;
        }
        out.rows.push_back(std::move(row));
    }
    return out;
}

SeedComparisonRow compareSeedValues(const std::vector<std::optional<double>>& a, const std::vector<std::optional<double>>& b,
                                    const BootstrapSettings& settings) {
    SeedComparisonRow row;
    row.a = summarizeSeedValues(a, settings);
    row.b = summarizeSeedValues(b, settings);
    if (row.a.mean && row.b.mean) row.difference = *row.b.mean - *row.a.mean;
    const auto ka = knownOf(a);
    const auto kb = knownOf(b);
    if (ka.size() < 2 || kb.size() < 2) return row;
    // One stream per metric; each resample draws |A| from A, then |B| from B (independent resampling).
    RandomStream rng(settings.seed);
    const int lastA = static_cast<int>(ka.size()) - 1, lastB = static_cast<int>(kb.size()) - 1;
    std::vector<double> diffs;
    diffs.reserve(static_cast<std::size_t>(std::max(settings.resamples, 0)));
    for (int k = 0; k < settings.resamples; ++k) {
        double ta = 0.0, tb = 0.0;
        for (std::size_t i = 0; i < ka.size(); ++i) ta += ka[static_cast<std::size_t>(rng.range(0, lastA))];
        for (std::size_t i = 0; i < kb.size(); ++i) tb += kb[static_cast<std::size_t>(rng.range(0, lastB))];
        diffs.push_back(tb / static_cast<double>(kb.size()) - ta / static_cast<double>(ka.size()));
    }
    if (diffs.empty()) {
        row.differenceLow = row.differenceHigh = row.difference;
    } else {
        const double tail = (1.0 - settings.level) / 2.0;
        row.differenceLow = stats::quantile7(diffs, tail);
        row.differenceHigh = stats::quantile7(diffs, 1.0 - tail);
    }
    return row;
}

ComparisonSample singleSampleStatement(std::size_t columns) {
    ComparisonSample s;
    s.perSide.assign(columns, 1);
    s.note = "one sample per side: no seed spread or interval; use studio analyze seeds-compare for seed-aware comparison";
    return s;
}

Json comparisonSampleToJson(const ComparisonSample& s) {
    Json j = Json::object();
    Json per = Json::array();
    for (int n : s.perSide) per.push(Json(n));
    j["per_side"] = std::move(per);
    j["seed_spread"] = s.seedSpread;
    j["interval"] = s.interval;
    j["note"] = s.note;
    return j;
}

Json seedComparisonToJson(const SeedComparison& c) {
    Json j = Json::object();
    j["schema"] = kSeedComparisonSchema;
    j["interpretation"] = kMetricInterpretation;
    Json specA = Json::object();
    specA["file"] = c.fileA;
    specA["sha256"] = c.shaA;
    j["spec"] = std::move(specA);
    Json specB = Json::object();
    specB["file"] = c.fileB;
    specB["sha256"] = c.shaB;
    j["against"] = std::move(specB);
    Json seeds = Json::array();
    for (auto s : c.seeds) seeds.push(Json(s));
    j["seeds"] = std::move(seeds);
    Json reals = Json::object();
    reals["spec"] = realisationsJson(c.seeds, c.hashesA);
    reals["against"] = realisationsJson(c.seeds, c.hashesB);
    j["realisations"] = std::move(reals);
    Json b = Json::object();
    b["seed"] = Json(c.bootstrap.seed);
    b["resamples"] = Json(c.bootstrap.resamples);
    b["level"] = Json(c.bootstrap.level);
    b["quantile"] = "type7";
    b["statistic"] = "mean; difference of means (against - spec), independent resampling";
    j["bootstrap"] = std::move(b);
    j["registry_size"] = Json(static_cast<std::uint64_t>(c.registrySize));
    j["metric_count"] = Json(static_cast<std::uint64_t>(c.rows.size()));
    ComparisonSample sample;
    const int n = static_cast<int>(c.seeds.size());
    sample.perSide = {n, n};
    sample.seedSpread = n >= 2;
    sample.interval = n >= 2;
    sample.note = n >= 2 ? std::to_string(n) + " seeds per side: seed spread (SD) and bootstrap intervals where a side has two or more known values"
                         : "one seed per side: no seed spread or interval";
    // FR-005 (research, 2026-12-25): how far the intervals can be trusted. Only for intervals that are given.
    const auto few = [](const SeedMetricStats& s) { return s.ciLow && s.known < 10; };
    if (std::any_of(c.rows.begin(), c.rows.end(), [&](const SeedComparisonRow& r) { return few(r.a) || few(r.b); }))
        sample.note += "; fewer than 10 seeds, the interval is too narrow to be read as 95 %";
    if (sample.interval && c.rows.size() > 1)
        sample.note += "; " + std::to_string(c.rows.size()) +
                       " metrics are compared, so some intervals leave out 0 by chance; a single row is no proof of a difference";
    j["sample"] = comparisonSampleToJson(sample);
    Json ms = Json::array();
    for (const auto& r : c.rows) {
        Json e = Json::object();
        e["id"] = r.id;
        e["family"] = r.family;
        e["kind"] = r.kind;
        const MetricSpec* spec = findMetricSpec(r.id);
        e["evidence_status"] = evidenceStatusName(spec ? spec->card.status : EvidenceStatus::Unchecked);
        e["spec"] = sideJson(r.a);
        e["against"] = sideJson(r.b);
        e["difference"] = numberOrNull(r.difference);
        e["difference_low"] = numberOrNull(r.differenceLow);
        e["difference_high"] = numberOrNull(r.differenceHigh);
        e["unknown_any"] = r.a.known == 0 || r.b.known == 0;
        ms.push(std::move(e));
    }
    j["metrics"] = std::move(ms);
    return j;
}

Json seedVarianceToJson(const SeedVariance& v) {
    Json j = Json::object();
    j["schema"] = kAnalyzeSeedsSchema;
    j["interpretation"] = kMetricInterpretation;
    Json seeds = Json::array();
    Json reals = Json::array();
    for (std::size_t i = 0; i < v.seeds.size(); ++i) {
        seeds.push(Json(v.seeds[i]));
        Json r = Json::object();
        r["seed"] = Json(v.seeds[i]);
        r["score_hash"] = i < v.scoreHashes.size() ? v.scoreHashes[i] : std::string();
        reals.push(std::move(r));
    }
    j["seeds"] = seeds;
    j["realisations"] = reals;
    Json b = Json::object();
    b["seed"] = Json(v.bootstrap.seed);
    b["resamples"] = Json(v.bootstrap.resamples);
    b["level"] = Json(v.bootstrap.level);
    b["quantile"] = "type7";
    b["statistic"] = "mean";
    j["bootstrap"] = b;
    j["registry_size"] = Json(static_cast<std::uint64_t>(v.registrySize));
    j["metric_count"] = Json(static_cast<std::uint64_t>(v.metrics.size()));
    Json ms = Json::array();
    for (const auto& m : v.metrics) {
        Json e = Json::object();
        e["id"] = m.id;
        e["family"] = m.family;
        e["kind"] = m.kind;
        const MetricSpec* spec = findMetricSpec(m.id);  // MG-730: the registry card status beside every value
        e["evidence_status"] = evidenceStatusName(spec ? spec->card.status : EvidenceStatus::Unchecked);
        e["known"] = Json(static_cast<std::uint64_t>(m.known));
        e["unknown"] = Json(static_cast<std::uint64_t>(m.unknown));
        e["unknown_all"] = m.known == 0;
        e["mean"] = numberOrNull(m.mean);
        e["sd"] = numberOrNull(m.sd);
        e["ci_low"] = numberOrNull(m.ciLow);
        e["ci_high"] = numberOrNull(m.ciHigh);
        ms.push(std::move(e));
    }
    j["metrics"] = ms;
    return j;
}

}  // namespace mg::analysis
