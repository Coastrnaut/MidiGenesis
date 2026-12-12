// MG-1230 Qt-free check core.rank_weak_dominance: the Chebyshev and weight-sweep rankers never place a candidate above
// one that weakly dominates it. AC-1 planted pool A=(0.5,0.9), B=(0.5,0.5), equal weights, ids B<A: Chebyshev ranks A
// first. AC-2 the same pool with sweep steps 4: A ahead of B in every one of the 5 weight vectors, B no wins, sweep winner
// A. AC-3 a tie pool without dominance, C=(0.7,0.5), D=(0.5,0.9), keeps the MG-647 order C, D. Each AC has a planted
// failure (the MG-647 comparator without the dominance step, an augmented Chebyshev score) that the check must detect.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include <optional>

#include "midigenesis/analysis/ranking.h"

namespace pools {
// Synthetic two- or three-objective candidates (registered metric ids as labels only, values on the 0..1 scale).
inline const std::vector<std::string>& labels() {
    static const std::vector<std::string> l = {"pitch.range_semitones", "rhythm.syncopation", "texture.polyphony_mean"};
    return l;
}
inline mg::analysis::RankCandidate cand(const std::string& id, const std::vector<std::optional<double>>& v) {
    mg::analysis::RankCandidate c;
    c.id = id;
    for (std::size_t k = 0; k < v.size(); ++k) {
        mg::analysis::MetricValue m;
        m.id = labels()[k];
        m.unknown = !v[k].has_value();
        m.value = v[k].value_or(0.0);
        m.raw = m.value;
        m.confidence = m.unknown ? 0.0 : 1.0;
        m.explanation = "synthetic pool value";
        c.metrics.push_back(m);
    }
    return c;
}
inline std::vector<mg::analysis::Objective> objectives(std::size_t m, std::vector<double> w = {}) {
    std::vector<mg::analysis::Objective> o;
    for (std::size_t k = 0; k < m; ++k) {
        mg::analysis::Objective x{labels()[k], mg::analysis::ObjectiveSense::More};
        if (k < w.size()) x.weight = w[k];
        o.push_back(x);
    }
    return o;
}
}  // namespace pools
namespace {
using namespace mg::analysis;
int failures = 0;
int planted = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++failures; }
}
std::vector<std::string> ids(const SelectionReport& r) {
    std::vector<std::string> out;
    for (const auto& c : r.order) out.push_back(c.id);
    return out;
}
// The MG-647 per-vector comparator without the MG-1230 dominance step (planted failure).
std::vector<std::string> oldOrder(std::vector<SelectedCandidate> c) {
    std::sort(c.begin(), c.end(), [](const SelectedCandidate& a, const SelectedCandidate& b) {
        if (a.score.has_value() != b.score.has_value()) return a.score.has_value();
        if (a.score && *a.score != *b.score) return *a.score < *b.score;
        if (a.resolvedObjectives != b.resolvedObjectives) return a.resolvedObjectives > b.resolvedObjectives;
        return a.id < b.id;
    });
    std::vector<std::string> out;
    for (const auto& x : c) out.push_back(x.id);
    return out;
}
// Augmented Chebyshev (planted failure for AC-3): score + rho * sum of weighted shortfalls, then id.
std::vector<std::string> augmentedOrder(const std::vector<SelectedCandidate>& c, const std::vector<double>& w, double rho) {
    double sum = 0.0;
    for (double x : w) sum += x;
    std::vector<std::pair<double, std::string>> s;
    for (const auto& x : c) {
        double total = 0.0;
        for (std::size_t k = 0; k < w.size(); ++k) total += w[k] / sum * (1.0 - x.values[k].value_or(0.0));
        s.push_back({*x.score + rho * total, x.id});
    }
    std::sort(s.begin(), s.end());
    std::vector<std::string> out;
    for (const auto& x : s) out.push_back(x.second);
    return out;
}
mg::Result<SelectionReport> rank(const std::vector<RankCandidate>& pool, RankerKind k, std::vector<double> w, std::size_t steps = 4) {
    SelectionOptions so;
    so.ranking.objectives = pools::objectives(2, std::move(w));
    so.ranker = k;
    so.sweepSteps = steps;
    return selectCandidates(pool, so);
}
std::vector<RankCandidate> abPool() { return {pools::cand("2-A", {0.5, 0.9}), pools::cand("1-B", {0.5, 0.5})}; }
}  // namespace

MG_TEST_MAIN(rank_weak_dominance_check) {
    const std::vector<std::string> AB{"2-A", "1-B"};
    // AC-1 chebyshev
    {
        auto r = rank(abPool(), RankerKind::Chebyshev, {1.0, 1.0});
        check(r.ok(), "AC-1 ok");
        if (r.ok()) {
            check(ids(r.value()) == AB, "AC-1 A ranks first");
            check(*r.value().order[0].score == *r.value().order[1].score && *r.value().order[0].score == 0.25, "AC-1 equal scores 0.25");
            const bool caught = oldOrder(r.value().order) != AB;
            check(caught, "AC-1 planted: the old tie-break puts B first");
            planted += caught ? 1 : 0;
            std::printf("chebyshev: %s first (old tie-break: %s first)\n", r.value().order[0].id.c_str(), oldOrder(r.value().order)[0].c_str());
        }
    }
    // AC-2 sweep: every vector of the grid, then the sweep aggregate
    {
        const auto grid = simplexWeightGrid(2, 4);
        check(grid.size() == 5, "AC-2 grid has 5 vectors");
        int ahead = 0;
        bool caught = false;
        for (const auto& w : grid) {
            auto r = rank(abPool(), RankerKind::Chebyshev, w);
            check(r.ok(), "AC-2 vector ok");
            if (!r.ok()) continue;
            if (ids(r.value()) == AB) ++ahead;
            if (oldOrder(r.value().order) != AB) caught = true;
        }
        check(ahead == 5, "AC-2 A ahead of B in every vector");
        auto s = rank(abPool(), RankerKind::Sweep, {1.0, 1.0}, 4);
        check(s.ok(), "AC-2 sweep ok");
        if (s.ok()) {
            check(s.value().sweepVectors == 5, "AC-2 5 sweep vectors");
            check(ids(s.value()) == AB, "AC-2 sweep winner A");
            for (const auto& c : s.value().order)
                if (c.id == "1-B") check(c.sweepWins == 0, "AC-2 B has no sweep win");
            std::printf("sweep: A ahead in %d/5 vectors, winner %s\n", ahead, s.value().order[0].id.c_str());
        }
        check(caught, "AC-2 planted: the old per-vector order puts B first on some vector");
        planted += caught ? 1 : 0;
    }
    // dominance chain of three tied members: A=(0.5,0.9) > B=(0.5,0.7) > E=(0.5,0.5), ids E<B<A... order A, B, E
    {
        std::vector<RankCandidate> pool{pools::cand("E", {0.5, 0.5}), pools::cand("B", {0.5, 0.7}), pools::cand("A", {0.5, 0.9})};
        auto r = rank(pool, RankerKind::Chebyshev, {1.0, 1.0});
        check(r.ok() && ids(r.value()) == std::vector<std::string>({"A", "B", "E"}), "chain A, B, E");
    }
    // AC-3 no dominance: C=(0.7,0.5), D=(0.5,0.9) keep the MG-647 order
    {
        std::vector<RankCandidate> pool{pools::cand("D", {0.5, 0.9}), pools::cand("C", {0.7, 0.5})};
        auto r = rank(pool, RankerKind::Chebyshev, {1.0, 1.0});
        check(r.ok(), "AC-3 ok");
        if (r.ok()) {
            const std::vector<std::string> CD{"C", "D"};
            check(ids(r.value()) == CD, "AC-3 order C, D unchanged");
            check(oldOrder(r.value().order) == CD, "AC-3 equals the MG-647 order");
            const bool caught = augmentedOrder(r.value().order, {1.0, 1.0}, 10.0) != CD;
            check(caught, "AC-3 planted: a large augmentation reorders the non-dominated pool");
            planted += caught ? 1 : 0;
        }
        for (const auto& w : simplexWeightGrid(2, 4)) {
            auto v = rank(pool, RankerKind::Chebyshev, w);
            check(v.ok() && ids(v.value()) == oldOrder(v.value().order), "AC-3 every vector keeps the MG-647 order");
        }
        std::printf("no dominance: order C, D\n");
    }
    std::printf("planted failures detected: %d/3\n", planted);
    check(planted == 3, "all planted failures detected");
    if (failures) return 1;
    std::printf("rank_weak_dominance_check: OK\n");
    return 0;
}
