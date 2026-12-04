// MG-647 (R6-010) Qt-free check core.r6_unknown_policy: one unknown policy for every ranker (pareto, composite,
// chebyshev, sweep): identical resolved values, unknowns never scored as 0, missingness counts and rates, all-unknown
// candidates last, the legacy pessimistic variant applied identically and named. Synthetic values only.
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
const RankerKind kAll[] = {RankerKind::Pareto, RankerKind::Composite, RankerKind::Chebyshev, RankerKind::Sweep};
const SelectedCandidate* byId(const SelectionReport& r, const std::string& id) {
    for (const auto& c : r.order) if (c.id == id) return &c;
    return nullptr;
}
SelectionReport sel(const std::vector<RankCandidate>& p, std::size_t m, RankerKind k, UnknownPolicy pol = UnknownPolicy::Incomparable) {
    SelectionOptions so;
    so.ranking.objectives = r6pools::objectives(m);
    so.ranking.unknownPolicy = pol;
    so.ranker = k;
    auto r = selectCandidates(p, so);
    check(r.ok(), "select " + rankerName(k));
    return r.ok() ? r.value() : SelectionReport{};
}
}  // namespace

MG_TEST_MAIN(r6_unknown_policy_check) {
    using r6pools::cand;
    // the one decision point
    check(!policyValue(std::nullopt, UnknownPolicy::Incomparable), "exclude keeps an unknown absent");
    check(policyValue(std::nullopt, UnknownPolicy::Pessimistic) == -1.0, "pessimistic maps an unknown to -1");
    check(policyValue(0.3, UnknownPolicy::Incomparable) == 0.3 && policyValue(0.3, UnknownPolicy::Pessimistic) == 0.3, "known values pass");
    check(unknownPolicyRule(UnknownPolicy::Incomparable).rfind("exclude", 0) == 0, "rule text starts with exclude");
    check(unknownPolicyFromName("exclude").ok() && unknownPolicyFromName("exclude").value() == UnknownPolicy::Incomparable, "alias exclude");
    check(unknownPolicyFromName("incomparable").ok() && unknownPolicyFromName("pessimistic").value() == UnknownPolicy::Pessimistic, "names");
    check(!unknownPolicyFromName("zero").ok() && unknownPolicyFromName("zero").error().code == "ranking.bad_options", "unknown policy name refused");

    // US2-AS1 / AS3: missingness and identical resolved values across rankers
    const auto pool = r6pools::missingPool();
    std::vector<SelectionReport> reps;
    for (auto k : kAll) reps.push_back(sel(pool, 2, k));
    for (const auto& r : reps) {
        const auto& d = r.diagnostic;
        const std::string tag = rankerName(r.ranker);
        check(r.policy == UnknownPolicy::Incomparable && unknownPolicyName(r.policy) == "incomparable", tag + ": policy incomparable");
        check(d.missingness.size() == 2 && d.missingness[0].known == 17 && d.missingness[0].unknown == 3, tag + ": objective 0 known 17");
        check(d.missingness.size() == 2 && d.missingness[1].known == 19 && d.missingness[1].unknown == 1, tag + ": objective 1 known 19");
        check(d.missingness.size() == 2 && std::abs(d.missingness[0].rate - 0.15) < 1e-12 && std::abs(d.missingness[1].rate - 0.05) < 1e-12,
              tag + ": rates 0.15 and 0.05");
        check(std::abs(d.missingRate - 0.1) < 1e-12, tag + ": overall 0.1");
        SelectionOptions so;
        so.ranking.objectives = r6pools::objectives(2);
        so.ranker = r.ranker;
        auto j = mg::Json::parse(selectionJson(r, so));
        check(j.ok() && j.value()["policy"].asString() == "incomparable" && j.value()["rule"].asString().rfind("exclude", 0) == 0, tag + ": json policy and rule");
        check(j.ok() && std::abs(j.value()["diagnostic"]["missing_rate"].asDouble(-1) - 0.1) < 1e-12, tag + ": json missing_rate printed");
        check(j.ok() && j.value()["diagnostic"]["missingness"].size() == 2, tag + ": json missingness");
    }
    for (std::size_t i = 0; i < pool.size(); ++i) {
        const auto* ref = byId(reps[0], pool[i].id);
        for (const auto& r : reps) {
            const auto* c = byId(r, pool[i].id);
            check(ref && c && c->values == ref->values && c->unknownObjectives == ref->unknownObjectives,
                  pool[i].id + ": identical resolved values in " + rankerName(r.ranker));
        }
    }
    std::printf("missingness: 17/20 and 19/20 known, overall rate 0.1, identical across 4 rankers\n");

    // US2-AS2: a known-high candidate with one unknown is never scored as 0
    {
        std::vector<RankCandidate> p = {cand("hi", {0.9, std::nullopt}), cand("mid", {0.5, 0.5})};
        auto comp = sel(p, 2, RankerKind::Composite);
        auto cheb = sel(p, 2, RankerKind::Chebyshev);
        const auto* h = byId(comp, "hi");
        check(h && h->score && std::abs(*h->score - 0.9) < 1e-12, "composite of hi = its known value 0.9");
        check(h && h->unknownObjectives == std::vector<std::string>{r6pools::labels()[1]}, "hi lists its unknown objective");
        const auto* hc = byId(cheb, "hi");
        // only the known objective: 0.5 * (1 - 0.9) = 0.05 (an unknown read as 0 would give 0.5)
        check(hc && hc->score && std::abs(*hc->score - 0.05) < 1e-12, "chebyshev of hi uses only the known objective");
        check(hc && hc->resolvedObjectives == 1, "hi has 1 resolved objective");
    }
    // US2-AS4: an all-unknown candidate has no score and is last under every scalarising ranker
    {
        std::vector<RankCandidate> p = {cand("aaa", {std::nullopt, std::nullopt}), cand("b", {0.1, 0.1}), cand("c", {0.2, 0.05})};
        for (auto k : {RankerKind::Composite, RankerKind::Chebyshev, RankerKind::Sweep}) {
            auto r = sel(p, 2, k);
            check(!r.order.empty() && r.order.back().id == "aaa" && !r.order.back().score, "all-unknown last, no score: " + rankerName(k));
        }
    }
    // US2-AS5: pessimistic named and applied by every ranker
    {
        std::vector<RankCandidate> p = {cand("hi", {0.9, std::nullopt}), cand("mid", {0.5, 0.5})};
        for (auto k : kAll) {
            auto r = sel(p, 2, k, UnknownPolicy::Pessimistic);
            const auto* h = byId(r, "hi");
            check(r.policy == UnknownPolicy::Pessimistic, "pessimistic named: " + rankerName(k));
            check(h && h->values.size() == 2 && h->values[1] == -1.0, "pessimistic resolved -1: " + rankerName(k));
            SelectionOptions so;
            so.ranking.objectives = r6pools::objectives(2);
            so.ranking.unknownPolicy = UnknownPolicy::Pessimistic;
            so.ranker = k;
            check(selectionJson(r, so).find("\"pessimistic\"") != std::string::npos, "pessimistic in json: " + rankerName(k));
        }
        auto comp = sel(p, 2, RankerKind::Composite, UnknownPolicy::Pessimistic);
        const auto* h = byId(comp, "hi");
        check(h && h->score && std::abs(*h->score - (0.9 - 1.0) / 2.0) < 1e-12, "pessimistic composite includes -1");
        auto cheb = sel(p, 2, RankerKind::Chebyshev, UnknownPolicy::Pessimistic);
        const auto* hc = byId(cheb, "hi");
        check(hc && hc->score && std::abs(*hc->score - 1.0) < 1e-12, "pessimistic chebyshev 0.5 * (1 - (-1)) = 1");
        // Pareto under pessimistic: hi (0.9, -1) and mid (0.5, 0.5) trade off -> same front
        auto par = sel(p, 2, RankerKind::Pareto, UnknownPolicy::Pessimistic);
        check(byId(par, "hi") && byId(par, "mid") && byId(par, "hi")->front == byId(par, "mid")->front, "pessimistic pareto trade-off");
        // default is never pessimistic
        check(SelectionOptions{}.ranking.unknownPolicy == UnknownPolicy::Incomparable, "default policy incomparable");
    }
    if (failures) {
        std::printf("r6_unknown_policy_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_unknown_policy_check: OK\n");
    return 0;
}
