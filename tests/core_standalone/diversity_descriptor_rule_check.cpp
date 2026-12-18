// MG-3527 Qt-free check: diversity search descriptor rule v1 (default, unchanged) and v2 (unknown axes left out).
//  - descriptorDistance: plain Euclidean without NaN; an unknown (NaN) axis is left out and the rest scaled by n / k.
//  - QdGrid: v1 refuses a NaN value as before; with the unknown bin each dimension has bins + 1 cells.
//  - baselineMetricDescriptor: on a planted song whose leap recovery is unknown, v1 gives the stored legacy value and v2
//    gives NaN; an unknown rule name is refused.
//  - Migration: the same planted search (seed, evaluations, grid) under v1 and v2, side by side. The v1 report has no
//    descriptor_rule; the v2 report records it and the unknown axes of its final set.
// Usage: diversity_descriptor_rule_check ; prints "diversity_descriptor_rule_check: OK" on success.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "../support/metric_reference_fixtures.h"
#include "midigenesis/evolution/diversity_search.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

MG_TEST_MAIN(diversity_descriptor_rule_check) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    // descriptorDistance
    CHECK(evo::descriptorDistance({0.0, 0.0}, {3.0, 4.0}) == 5.0);
    CHECK(std::fabs(evo::descriptorDistance({0.0, nan}, {3.0, 0.5}) - std::sqrt(9.0 * 2.0)) < 1e-12);
    CHECK(evo::descriptorDistance({nan, nan}, {1.0, 1.0}) == 0.0);
    CHECK(std::isinf(evo::descriptorDistance({0.0}, {0.0, 1.0})));
    // QdGrid
    auto g1 = evo::QdGrid::make({0.0, 0.0}, {1.0, 1.0}, {4, 4});
    CHECK(g1 && g1.value().cells() == 16 && !g1.value().cellOf({0.5, nan}));
    CHECK(g1.value().cellOf({0.6, 0.1}).value() == 2 * 4 + 0);
    auto g2 = evo::QdGrid::make({0.0, 0.0}, {1.0, 1.0}, {4, 4}, true);
    CHECK(g2 && g2.value().cells() == 25);
    CHECK(g2.value().cellOf({0.6, 0.1}).value() == 2 * 5 + 0);
    CHECK(g2.value().cellOf({0.6, nan}).value() == 2 * 5 + 4);
    CHECK(g2.value().coordsOf(2 * 5 + 4) == (std::vector<int>{2, 4}));

    // baselineMetricDescriptor on a planted song: dissonant_cluster has no leap, so leap recovery is unknown (v2 metrics)
    const Composition song = testfx::fxDissonantCluster();
    const std::vector<std::string> ids = {"melody.leap_recovery", "rhythm.diversity"};
    auto d1 = evo::baselineMetricDescriptor(ids);
    auto d2 = evo::baselineMetricDescriptor(ids, "v2");
    CHECK(d1 && d2 && !evo::baselineMetricDescriptor(ids, "v3"));
    const auto a = d1.value()(song), b = d2.value()(song);
    CHECK(a.size() == 2 && b.size() == 2);
    CHECK(a[0] == 1.0 && std::isnan(b[0]));  // v1: the stored legacy value; v2: an unknown axis
    CHECK(a[1] == b[1] && std::isfinite(b[1]));

    // Migration: one planted search under both rules
    evo::DiversityConfig cfg;
    cfg.method = evo::DiversityMethod::QualityDiversity;
    cfg.evaluations = 24;
    cfg.seed = 7;
    cfg.gridLow = {0.0, 0.0};
    cfg.gridHigh = {1.0, 1.0};
    cfg.gridBins = {4, 4};
    const evo::ScoreFn fitness = [](const Composition& c) {
        std::size_t n = 0;
        for (const auto& t : c.tracks) n += t.notes.size();
        return static_cast<double>(n % 97) / 97.0;
    };
    evo::CompositionSearchOptions opt;
    opt.descriptorMetrics = ids;
    auto r1 = evo::diversitySearchCompositions(song, cfg, fitness, opt);
    cfg.descriptorRule = "v2";
    auto r2 = evo::diversitySearchCompositions(song, cfg, fitness, opt);
    CHECK(r1 && r2);
    const Json j1 = r1.value().report.toJson(), j2 = r2.value().report.toJson();
    CHECK(!j1.contains("descriptor_rule") && !j1.contains("unknown_axes"));
    CHECK(j2["descriptor_rule"].asString() == "v2" && j2["unknown_axes"].isArray());
    CHECK(j1["grid_cells"].asDouble() == 16.0 && j2["grid_cells"].asDouble() == 25.0);
    std::size_t unknownMembers = 0;
    for (const auto& m : r2.value().finalSet) if (std::isnan(m.descriptor[0]) || std::isnan(m.descriptor[1])) ++unknownMembers;
    CHECK(unknownMembers == j2["unknown_axes"].size());
    CHECK(unknownMembers > 0);  // the seed's leap recovery is unknown, so some member keeps an unknown axis
    cfg.descriptorRule = "v3";
    CHECK(!evo::validateDiversityConfig(cfg));
    std::printf("migration v1: %s\n", j1.dump().c_str());
    std::printf("migration v2: %s\n", j2.dump().c_str());
    std::printf("diversity_descriptor_rule_check: OK\n");
    return 0;
}
