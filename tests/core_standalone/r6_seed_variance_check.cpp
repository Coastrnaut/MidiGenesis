// MG-667 (R6-005) core.r6_seed_variance: Qt-free check of the seed-variance aggregation of the registry report engine.
// Hand-computed statistics (1..5: mean 3, sample SD sqrt(2.5)), constant, single-known, all-unknown and NaN inputs, the
// fixed bootstrap settings (seed 20261203, 10,000 resamples, 95%, quantile type 7, statistic mean), n bounds, error
// pass-through without a partial result, and byte-identical JSON on a rerun.
// Usage: r6_seed_variance_check ; prints "r6_seed_variance_check: OK" on success.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "metric_reference_fixtures.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/core/json.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

using Values = std::vector<std::optional<double>>;

bool near(double a, double b) { return std::fabs(a - b) < 1e-12; }

int handComputed() {
    const SeedMetricStats s = summarizeSeedValues(Values{1.0, 2.0, 3.0, 4.0, 5.0});
    CHECK(s.known == 5 && s.unknown == 0);
    CHECK(s.mean && near(*s.mean, 3.0));
    CHECK(s.sd && near(*s.sd, std::sqrt(2.5)));
    CHECK(s.ciLow && s.ciHigh);
    CHECK(*s.ciLow >= 1.0 && *s.ciHigh <= 5.0 && *s.ciLow <= 3.0 && *s.ciHigh >= 3.0 && *s.ciLow < *s.ciHigh);
    const SeedMetricStats again = summarizeSeedValues(Values{1.0, 2.0, 3.0, 4.0, 5.0});
    CHECK(*again.ciLow == *s.ciLow && *again.ciHigh == *s.ciHigh);  // fixed bootstrap seed: identical on every run
    // A different bootstrap seed gives a different interval on a sample with many distinct resample means (with five
    // values the percentiles fall on the same grid points): the seed is really used.
    Values wide;
    for (int i = 1; i <= 20; ++i) wide.emplace_back(std::sqrt(static_cast<double>(i)) + 0.01 * i * i);
    BootstrapSettings other;
    other.seed = 7;
    const SeedMetricStats w1 = summarizeSeedValues(wide);
    const SeedMetricStats w2 = summarizeSeedValues(wide, other);
    CHECK(*w1.ciLow != *w2.ciLow || *w1.ciHigh != *w2.ciHigh);
    return 0;
}

int edgeCases() {
    const SeedMetricStats c = summarizeSeedValues(Values{0.25, 0.25, 0.25});
    CHECK(c.known == 3 && c.sd && *c.sd == 0.0 && *c.ciLow == 0.25 && *c.ciHigh == 0.25 && *c.mean == 0.25);
    const SeedMetricStats one = summarizeSeedValues(Values{std::nullopt, 0.4, std::nullopt});
    CHECK(one.known == 1 && one.unknown == 2 && one.mean && *one.mean == 0.4 && !one.sd && !one.ciLow && !one.ciHigh);
    const SeedMetricStats none = summarizeSeedValues(Values{std::nullopt, std::nullopt});
    CHECK(none.known == 0 && none.unknown == 2 && !none.mean && !none.sd && !none.ciLow && !none.ciHigh);
    const SeedMetricStats nan = summarizeSeedValues(Values{std::numeric_limits<double>::quiet_NaN(), 0.5, 0.7});
    CHECK(nan.known == 2 && nan.unknown == 1 && near(*nan.mean, 0.6));
    const SeedMetricStats partial = summarizeSeedValues(Values{0.2, std::nullopt, 0.4, 0.6});
    CHECK(partial.known == 3 && partial.unknown == 1 && near(*partial.mean, 0.4) && near(*partial.sd, 0.2));
    return 0;
}

// Realise seed s as the reference fixture number (s - 1) % count: seed-dependent songs, no I/O.
SeedRealise fixtureRealise() {
    return [](std::uint64_t seed) -> Result<SeedRealisation> {
        auto fx = testfx::metricReferenceFixtures();
        auto& [name, c] = fx[static_cast<std::size_t>((seed - 1) % fx.size())];
        return SeedRealisation{c, "hash-" + name};
    };
}

int aggregation() {
    for (int bad : {0, -1, kMaxSeedVarianceN + 1}) {
        auto r = seedVariance(fixtureRealise(), bad);
        CHECK(!r.ok() && r.error().code == "analysis.seeds.n");
    }
    // A failing realisation is passed through; no partial result.
    auto failing = seedVariance([](std::uint64_t seed) -> Result<SeedRealisation> {
        if (seed == 3) return Result<SeedRealisation>::fail("ws.import.plan", "planted failure");
        return SeedRealisation{testfx::fxBase(), "h"};
    }, 5);
    CHECK(!failing.ok() && failing.error().code == "ws.import.plan");

    auto v = seedVariance(fixtureRealise(), 5);
    CHECK(v.ok());
    CHECK(v->seeds == (std::vector<std::uint64_t>{1, 2, 3, 4, 5}));
    CHECK(v->scoreHashes.size() == 5);
    CHECK(v->registrySize == metricCount() && v->metrics.size() == metricCount());
    const auto& reg = metricRegistry();
    for (std::size_t i = 0; i < reg.size(); ++i) {
        const auto& m = v->metrics[i];
        CHECK(m.id == reg[i].id && m.family == reg[i].family && m.kind == kindName(reg[i].kind));
        CHECK(m.known + m.unknown == 5);
        CHECK(m.known == 0 ? !m.mean : m.mean.has_value());
    }
    // Per-metric statistics equal summarizeSeedValues over the per-seed report values.
    std::vector<RegistryReport> reports;
    for (std::uint64_t s = 1; s <= 5; ++s) reports.push_back(registryReport(fixtureRealise()(s)->score));
    for (std::size_t i = 0; i < reg.size(); ++i) {
        Values vals;
        for (const auto& r : reports) vals.push_back(r.values[i].unknown ? std::nullopt : std::optional<double>(r.values[i].value));
        const auto expect = summarizeSeedValues(vals);
        CHECK(expect.known == v->metrics[i].known && expect.mean == v->metrics[i].mean && expect.sd == v->metrics[i].sd &&
              expect.ciLow == v->metrics[i].ciLow && expect.ciHigh == v->metrics[i].ciHigh);
    }

    const Json j = seedVarianceToJson(v.value());
    CHECK(j["schema"].asString() == kAnalyzeSeedsSchema);
    CHECK(j["interpretation"].asString() == kMetricInterpretation);
    CHECK(static_cast<std::size_t>(j["metric_count"].asInt()) == metricCount());
    CHECK(static_cast<std::size_t>(j["registry_size"].asInt()) == metricCount());
    CHECK(j["seeds"].size() == 5 && j["realisations"].size() == 5);
    CHECK(j["realisations"].asArray()[0]["seed"].asInt() == 1 && j["realisations"].asArray()[0]["score_hash"].isString());
    const Json& b = j["bootstrap"];
    CHECK(b["seed"].asInt() == 20261203 && b["resamples"].asInt() == 10000 && b["level"].asDouble() == 0.95);
    CHECK(b["quantile"].asString() == "type7" && b["statistic"].asString() == "mean");
    std::size_t nullMeans = 0;
    for (const auto& m : j["metrics"].asArray()) {
        const std::int64_t known = m["known"].asInt();
        CHECK(m["unknown_all"].asBool() == (known == 0));
        if (known == 0) {
            ++nullMeans;
            CHECK(m["mean"].isNull() && m["sd"].isNull() && m["ci_low"].isNull() && m["ci_high"].isNull());
        } else {
            CHECK(m["mean"].isNumber());
        }
        if (known < 2) CHECK(m["sd"].isNull() && m["ci_low"].isNull() && m["ci_high"].isNull());
    }
    // All-unknown metrics appear: a run over the empty song only.
    auto empty = seedVariance([](std::uint64_t) -> Result<SeedRealisation> { return SeedRealisation{Composition{}, "e"}; }, 2);
    CHECK(empty.ok());
    std::size_t allUnknown = 0;
    for (const auto& m : empty->metrics) allUnknown += m.known == 0 ? 1 : 0;
    CHECK(allUnknown > 0);
    const Json je = seedVarianceToJson(empty.value());
    for (const auto& m : je["metrics"].asArray())
        if (m["known"].asInt() == 0) CHECK(m["mean"].isNull());
    // Byte-identical on a rerun.
    CHECK(seedVarianceToJson(seedVariance(fixtureRealise(), 5).value()).dump(1) == j.dump(1));
    std::printf("seed_variance: metrics=%zu seeds=5 all_unknown_metrics=%zu (fixtures) %zu (empty song)\n", v->metrics.size(), nullMeans,
                allUnknown);
    return 0;
}

}  // namespace

MG_TEST_MAIN(r6_seed_variance_check) {
    if (int r = handComputed()) return r;
    if (int r = edgeCases()) return r;
    if (int r = aggregation()) return r;
    std::printf("r6_seed_variance_check: OK\n");
    return 0;
}
