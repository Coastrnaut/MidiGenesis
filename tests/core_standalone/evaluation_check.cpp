// Qt-free evaluation check (MG-285+): links only mg_core and runs in every preset including the core-only one.
// Each evaluation feature (MG-285 human study analysis, MG-286 comparative benchmark, MG-287 metric validity)
// appends a step. All data are constructed or synthetic test values; nothing here is human evidence.
#include <cmath>
#include <cstdio>
#include <string>

#include "midigenesis/analysis/human_study.h"
#include "midigenesis/analysis/paired_stats.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

int main() {
    // MG-285: exact signed-rank, Holm, rank-biserial, bootstrap
    auto s = mg::stats::wilcoxonSignedRank({1, -2, 3, 4, 5, 6});
    CHECK(s.exact && s.wPlus == 19.0 && s.wMinus == 2.0);
    CHECK(std::abs(s.pTwoSided - 6.0 / 64.0) < 1e-12);
    CHECK(std::abs(mg::stats::rankBiserial(s) - 17.0 / 21.0) < 1e-12);
    auto h = mg::stats::holm({{"a", 0.01}, {"b", std::nullopt}}, 0.05);
    CHECK(h.size() == 2 && h[0].rejected && !h[1].run && h[1].adjustedP == 1.0);
    auto b = mg::stats::bootstrapRankBiserial({1, 2, -1, 3, 2, 1, -0.5, 2}, 1000, 20261130);
    CHECK(b.low <= b.estimate && b.estimate <= b.high);
    // MG-285: synthetic study (labelled, never human evidence)
    mg::study::SyntheticSpec spec;
    spec.armShift["A1"] = 1.0;
    auto data = mg::study::synthesize(spec);
    CHECK(data.provenance == "synthetic-test" && !mg::study::isHumanEvidence(data));
    mg::study::AnalysisPlan plan;
    plan.comparisons = {{"A1 vs A0", "A1", "A0"}};
    plan.preregisteredFamily = false;
    plan.resamples = 200;
    auto rep = mg::study::analyze(data, plan);
    CHECK(rep.ok() && rep.value().label == mg::study::kSyntheticLabel && rep.value().results.front().test.pTwoSided < 0.01);
    std::printf("evaluation_check: OK\n");
    return 0;
}
