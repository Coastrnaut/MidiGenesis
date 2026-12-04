// MG-647 (R6-010) Qt-free check core.r6_objective_conflict: the objective-conflict diagnostic (Kendall tau-b per
// objective pair over pairwise-resolved candidates, n, conflicting flag, not-estimable reason, first-front size) on
// synthetic pools with known tau and front size, and its presence in every report (rankingJson and selectionJson for
// every ranker). Synthetic values only; no provider, no network, no file input.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <string>

#include "../support/r6_ranking_pools.h"
#include "midigenesis/core/json.h"

namespace {
using namespace mg::analysis;
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++failures; }
}
bool near(const std::optional<double>& a, double b) { return a && std::abs(*a - b) < 1e-12; }

ConflictDiagnostic diag(const std::vector<RankCandidate>& pool, std::size_t m) {
    RankingOptions o;
    o.objectives = r6pools::objectives(m);
    auto r = rankCandidates(pool, o);
    check(r.ok(), "rankCandidates ok");
    return r.ok() ? r.value().diagnostic : ConflictDiagnostic{};
}
}  // namespace

MG_TEST_MAIN(r6_objective_conflict_check) {
    // US1-AS1 identical orderings
    {
        auto d = diag(r6pools::identicalPool(), 2);
        check(d.pairs.size() == 1 && near(d.pairs[0].tau, 1.0), "AS1 tau = 1");
        check(d.pairs.size() == 1 && !d.pairs[0].conflicting && d.pairs[0].n == 10, "AS1 not conflicting, n 10");
        check(d.frontSize == 1 && d.candidates == 10, "AS1 front size 1 of 10");
        std::printf("identical: tau %.3f front %zu\n", d.pairs.empty() || !d.pairs[0].tau ? 0.0 : *d.pairs[0].tau, d.frontSize);
    }
    // US1-AS2 reversed
    {
        auto d = diag(r6pools::reversedPool(), 2);
        check(d.pairs.size() == 1 && near(d.pairs[0].tau, -1.0), "AS2 tau = -1");
        check(d.pairs.size() == 1 && d.pairs[0].conflicting, "AS2 conflicting");
        check(d.frontSize == 10, "AS2 front size 10");
        std::printf("reversed: tau %.3f front %zu\n", d.pairs.empty() || !d.pairs[0].tau ? 0.0 : *d.pairs[0].tau, d.frontSize);
    }
    // US1-AS3 hand-computed tau-b with ties
    {
        auto d = diag(r6pools::tiePool(), 2);
        const double expect = 7.0 / std::sqrt(90.0);
        check(d.pairs.size() == 1 && near(d.pairs[0].tau, expect), "AS3 tau-b = 7/sqrt(90)");
        check(d.pairs.size() == 1 && d.pairs[0].n == 5 && d.pairs[0].reason.empty(), "AS3 n 5");
        auto direct = kendallTauB({0.1, 0.2, 0.2, 0.3, 0.4}, {0.1, 0.3, 0.2, 0.5, 0.4});
        check(near(direct.tau, expect), "kendallTauB direct");
        std::printf("ties: tau %.12f (expected %.12f)\n", d.pairs.empty() || !d.pairs[0].tau ? 0.0 : *d.pairs[0].tau, expect);
    }
    // US1-AS4 not estimable: too_few and constant, never 0
    {
        using r6pools::cand;
        std::vector<RankCandidate> few = {cand("a", {0.5, std::nullopt}), cand("b", {std::nullopt, 0.4}), cand("c", {0.3, 0.2})};
        auto d = diag(few, 2);
        check(d.pairs.size() == 1 && !d.pairs[0].tau && d.pairs[0].reason == "too_few" && d.pairs[0].n == 1, "AS4 too_few");
        check(d.pairs.size() == 1 && !d.pairs[0].conflicting, "AS4 too_few not conflicting");
        std::vector<RankCandidate> flat = {cand("a", {0.5, 0.1}), cand("b", {0.5, 0.4}), cand("c", {0.5, 0.9})};
        d = diag(flat, 2);
        check(d.pairs.size() == 1 && !d.pairs[0].tau && d.pairs[0].reason == "constant" && d.pairs[0].n == 3, "AS4 constant");
        check(d.pairs.size() == 1 && !d.pairs[0].conflicting, "AS4 constant not conflicting");
        check(kendallTauB({0.1}, {0.2}).reason == "too_few", "kendallTauB n 1 too_few");
    }
    // US1-AS5 three objectives: 3 pairs in fixed order; the diagnostic is in every report
    {
        using r6pools::cand;
        std::vector<RankCandidate> p = {cand("a", {0.1, 0.9, 0.5}), cand("b", {0.5, 0.5, 0.2}), cand("c", {0.9, 0.1, 0.8}),
                                        cand("d", {0.3, 0.6, 0.4})};
        auto d = diag(p, 3);
        check(d.pairs.size() == 3, "AS5 3 pairs");
        if (d.pairs.size() == 3) {
            check(d.pairs[0].a == 0 && d.pairs[0].b == 1 && d.pairs[1].a == 0 && d.pairs[1].b == 2 && d.pairs[2].a == 1 && d.pairs[2].b == 2,
                  "AS5 pair order");
            check(d.pairs[0].metricA == r6pools::labels()[0] && d.pairs[2].metricB == r6pools::labels()[2], "AS5 metric ids");
            check(near(d.pairs[0].tau, -1.0) && d.pairs[0].conflicting, "AS5 pair (0,1) reversed");
        }
        RankingOptions ro;
        ro.objectives = r6pools::objectives(3);
        auto rr = rankCandidates(p, ro);
        auto j = mg::Json::parse(rankingJson(rr.value(), ro));
        check(j.ok() && j.value()["diagnostic"]["pairs"].size() == 3, "rankingJson carries the diagnostic");
        check(j.ok() && j.value()["diagnostic"]["front_size"].asInt(-1) == static_cast<std::int64_t>(d.frontSize), "rankingJson front_size");
        for (auto k : {RankerKind::Pareto, RankerKind::Composite, RankerKind::Chebyshev, RankerKind::Sweep}) {
            SelectionOptions so;
            so.ranking = ro;
            so.ranker = k;
            auto s = selectCandidates(p, so);
            check(s.ok(), "select " + rankerName(k));
            if (!s.ok()) continue;
            check(s.value().diagnostic.pairs.size() == 3 && s.value().diagnostic.frontSize == d.frontSize, "diagnostic in report " + rankerName(k));
            auto sj = mg::Json::parse(selectionJson(s.value(), so));
            check(sj.ok() && sj.value()["diagnostic"]["pairs"].size() == 3 && !sj.value()["diagnostic"]["missingness"].isNull(),
                  "selectionJson diagnostic " + rankerName(k));
        }
    }
    // Edge cases: empty pool and single objective
    {
        auto d = diag({}, 2);
        check(d.candidates == 0 && d.frontSize == 0, "empty pool front 0");
        check(d.pairs.size() == 1 && d.pairs[0].n == 0 && d.pairs[0].reason == "too_few" && !d.pairs[0].tau, "empty pool pair too_few");
        check(d.missingness.size() == 2 && d.missingness[0].rate == 0.0 && d.missingRate == 0.0, "empty pool rates 0");
        auto s = diag(r6pools::identicalPool(), 1);
        check(s.pairs.empty() && s.frontSize == 1 && s.missingness.size() == 1, "single objective: 0 pairs, front and missingness");
    }
    if (failures) {
        std::printf("r6_objective_conflict_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_objective_conflict_check: OK\n");
    return 0;
}
