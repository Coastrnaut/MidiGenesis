// MG-647 (R6-010) Qt-free check core.r6_chebyshev: Chebyshev scalarisation and the simplex weight sweep as selectable
// rankers, refusals with ranking.bad_options, default order unchanged and deterministic selection JSON.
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
const SelectedCandidate* byId(const SelectionReport& r, const std::string& id) {
    for (const auto& c : r.order) if (c.id == id) return &c;
    return nullptr;
}
std::size_t binom(std::size_t n, std::size_t k) {
    std::size_t r = 1;
    for (std::size_t i = 1; i <= k; ++i) r = r * (n - k + i) / i;
    return r;
}
std::vector<RankCandidate> abc() {
    using r6pools::cand;
    return {cand("A", {0.9, 0.2}), cand("B", {0.6, 0.6}), cand("C", {0.2, 0.9})};
}
}  // namespace

MG_TEST_MAIN(r6_chebyshev_check) {
    // US3-AS1 equal weights
    {
        SelectionOptions so;
        so.ranking.objectives = r6pools::objectives(2);
        so.ranker = RankerKind::Chebyshev;
        auto r = selectCandidates(abc(), so);
        check(r.ok(), "AS1 ok");
        if (r.ok()) {
            const auto& o = r.value().order;
            check(o.size() == 3 && o[0].id == "B" && o[1].id == "A" && o[2].id == "C", "AS1 order B, A, C");
            check(std::abs(*byId(r.value(), "A")->score - 0.4) < 1e-12 && std::abs(*byId(r.value(), "B")->score - 0.2) < 1e-12 &&
                      std::abs(*byId(r.value(), "C")->score - 0.4) < 1e-12,
                  "AS1 scores 0.4, 0.2, 0.4");
            std::printf("chebyshev equal: A %.3f B %.3f C %.3f\n", *byId(r.value(), "A")->score, *byId(r.value(), "B")->score, *byId(r.value(), "C")->score);
        }
    }
    // US3-AS2 weights (3, 1)
    {
        SelectionOptions so;
        so.ranking.objectives = r6pools::objectives(2, {3.0, 1.0});
        so.ranker = RankerKind::Chebyshev;
        auto r = selectCandidates(abc(), so);
        check(r.ok() && std::abs(*byId(r.value(), "A")->score - 0.2) < 1e-12, "AS2 A = max(0.075, 0.2) = 0.2");
        check(r.ok() && std::abs(*byId(r.value(), "B")->score - 0.3) < 1e-12 && std::abs(*byId(r.value(), "C")->score - 0.6) < 1e-12, "AS2 B 0.3, C 0.6");
        check(r.ok() && r.value().order[0].id == "A" && r.value().order[1].id == "B" && r.value().order[2].id == "C", "AS2 order by score");
        check(chebyshevScore({0.9, 0.2}, {3.0, 1.0}) && std::abs(*chebyshevScore({0.9, 0.2}, {3.0, 1.0}) - 0.2) < 1e-12, "chebyshevScore direct");
        check(!chebyshevScore({std::nullopt, 0.5}, {1.0, 0.0}), "no resolved weighted objective -> no score");
    }
    // US3-AS3 sweep grid of 4 steps over 3 objectives
    {
        auto g = simplexWeightGrid(3, 4);
        check(g.size() == 15, "AS3 15 vectors");
        bool sums = true;
        for (const auto& w : g) {
            double s = 0;
            for (double x : w) s += x;
            sums = sums && std::abs(s - 1.0) < 1e-12 && w.size() == 3;
        }
        check(sums, "AS3 each vector sums to 1");
        for (std::size_t m = 1; m <= 5; ++m)
            for (std::size_t st = 1; st <= 6; ++st) check(simplexWeightGrid(m, st).size() == binom(st + m - 1, m - 1), "grid count C(steps+m-1, m-1)");
        using r6pools::cand;
        std::vector<RankCandidate> p = {cand("x", {0.3, 0.7, 0.2}), cand("best", {0.95, 0.95, 0.95}), cand("y", {0.8, 0.1, 0.5}),
                                        cand("z", {0.5, 0.5, 0.5})};
        SelectionOptions so;
        so.ranking.objectives = r6pools::objectives(3);
        so.ranker = RankerKind::Sweep;
        auto r = selectCandidates(p, so);
        check(r.ok() && r.value().sweepVectors == 15, "AS3 report lists 15 vectors");
        check(r.ok() && r.value().order[0].id == "best" && r.value().order[0].sweepWins == 15, "AS3 strict best wins 15");
        auto j = r.ok() ? mg::Json::parse(selectionJson(r.value(), so)) : mg::Result<mg::Json>::fail("x", "x");
        check(j.ok() && j.value()["sweep_vectors"].asInt() == 15, "AS3 json sweep_vectors");
        std::printf("sweep: %zu vectors, best wins %zu\n", r.ok() ? r.value().sweepVectors : 0, r.ok() ? r.value().order[0].sweepWins : 0);
    }
    // US3-AS4 refusals
    {
        check(!rankerFromName("borda").ok() && rankerFromName("borda").error().code == "ranking.bad_options", "AS4 unknown ranker name");
        for (auto n : {"pareto", "composite", "chebyshev", "sweep"})
            check(rankerFromName(n).ok() && rankerName(rankerFromName(n).value()) == n, std::string("ranker name round trip ") + n);
        SelectionOptions so;
        so.ranking.objectives = r6pools::objectives(2, {0.0, 0.0});
        so.ranker = RankerKind::Chebyshev;
        auto r = selectCandidates(abc(), so);
        check(!r.ok() && r.error().code == "ranking.bad_options", "AS4 all-zero chebyshev weights refused");
        so.ranking.objectives = r6pools::objectives(2);
        so.ranker = RankerKind::Sweep;
        so.sweepSteps = 0;
        r = selectCandidates(abc(), so);
        check(!r.ok() && r.error().code == "ranking.bad_options", "AS4 sweep steps 0 refused");
        so.ranking.objectives = r6pools::objectives(3);
        so.sweepSteps = 200;  // C(202, 2) = 20301 > 10000
        r = selectCandidates(abc(), so);
        check(!r.ok() && r.error().code == "ranking.bad_options", "AS4 oversize sweep refused");
    }
    // US3-AS5 default ranker = the rankCandidates order, unchanged
    {
        const auto c = syntheticRankingCandidates();
        SelectionOptions so;
        so.ranking.objectives = syntheticRankingObjectives();
        check(so.ranker == RankerKind::Pareto, "AS5 default ranker pareto");
        auto s = selectCandidates(c, so);
        auto base = rankCandidates(c, so.ranking);
        bool same = s.ok() && base.ok() && s.value().order.size() == base.value().ranked.size();
        for (std::size_t i = 0; same && i < s.value().order.size(); ++i)
            same = s.value().order[i].id == base.value().ranked[i].id && s.value().order[i].front == base.value().ranked[i].front;
        check(same, "AS5 pareto order equals rankCandidates order");
        // determinism
        for (auto k : {RankerKind::Pareto, RankerKind::Composite, RankerKind::Chebyshev, RankerKind::Sweep}) {
            so.ranker = k;
            auto a = selectCandidates(c, so), b = selectCandidates(c, so);
            const auto ja = selectionJson(a.value(), so), jb = selectionJson(b.value(), so);
            check(ja == jb, "deterministic selectionJson " + rankerName(k));
            auto pj = mg::Json::parse(ja);
            check(pj.ok() && pj.value()["schema"].asString() == kSelectionSchemaVersion && pj.value()["ranker"].asString() == rankerName(k),
                  "schema and ranker " + rankerName(k));
            check(pj.ok() && pj.value()["order"].size() == c.size(), "order size " + rankerName(k));
        }
    }
    if (failures) {
        std::printf("r6_chebyshev_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_chebyshev_check: OK\n");
    return 0;
}
