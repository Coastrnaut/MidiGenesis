// MG-274 multiobjective ranking (written before implementation). Synthetic objective vectors only; no human data.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>
#include <limits>
#include <set>

#include "midigenesis/analysis/ranking.h"

using namespace mg;
using namespace mg::analysis;

namespace {
const char* kA = "harmony.dissonance_rate";
const char* kB = "melody.stepwise_ratio";
const char* kC = "rhythm.syncopation";

RankCandidate cand(const std::string& id, const std::vector<std::optional<double>>& v, const std::vector<std::string>& ids = {kA, kB, kC}) {
    RankCandidate c;
    c.id = id;
    for (std::size_t i = 0; i < v.size(); ++i) {
        MetricValue m;
        m.id = ids[i];
        m.unknown = !v[i].has_value();
        m.value = v[i].value_or(0.0);
        m.raw = m.value;
        m.confidence = m.unknown ? 0.0 : 1.0;
        c.metrics.push_back(m);
    }
    return c;
}
RankingOptions opts2() {
    RankingOptions o;
    o.objectives = {{kA, ObjectiveSense::More}, {kB, ObjectiveSense::More}};
    return o;
}
const RankedCandidate& byId(const RankingResult& r, const std::string& id) {
    for (const auto& c : r.ranked) if (c.id == id) return c;
    throw std::logic_error("missing " + id);
}
// independent definitional dominance (test-side oracle)
bool dom(const std::vector<std::optional<double>>& a, const std::vector<std::optional<double>>& b, UnknownPolicy p) {
    bool strict = false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if ((!a[i] || !b[i]) && p == UnknownPolicy::Incomparable) return false;
        double x = a[i] ? *a[i] : -1.0, y = b[i] ? *b[i] : -1.0;
        if (x < y) return false;
        if (x > y) strict = true;
    }
    return strict;
}
}  // namespace

class TestRanking : public QObject {
    Q_OBJECT
private slots:
    // ---------------- US1 ----------------
    void objectiveScale() {
        MetricValue v{kA, 0.3, "", 0.3, 1.0, false, ""};
        QCOMPARE(*objectiveValue({kA, ObjectiveSense::More}, &v), 0.3);
        QVERIFY(std::abs(*objectiveValue({kA, ObjectiveSense::Less}, &v) - 0.7) < 1e-12);
        Objective t{kA, ObjectiveSense::Target, 1.0, 0.2, 0.4};
        QCOMPARE(*objectiveValue(t, &v), 1.0);
        v.value = 0.5;
        QVERIFY(std::abs(*objectiveValue(t, &v) - 0.5) < 1e-12);  // d 0.1 / w 0.2
        v.value = 1.0;
        QCOMPARE(*objectiveValue(t, &v), 0.0);
        v.unknown = true;
        QVERIFY(!objectiveValue(t, &v));
        QVERIFY(!objectiveValue(t, nullptr));
        QCOMPARE(senseName(ObjectiveSense::Target), std::string("target"));
    }
    void dominanceDefinition() {
        using V = std::vector<std::optional<double>>;
        QVERIFY(objectiveDominates(V{0.5, 0.5}, V{0.4, 0.5}, UnknownPolicy::Incomparable));
        QVERIFY(!objectiveDominates(V{0.5, 0.5}, V{0.5, 0.5}, UnknownPolicy::Incomparable));  // equal: no strict gain
        QVERIFY(!objectiveDominates(V{0.6, 0.4}, V{0.5, 0.5}, UnknownPolicy::Incomparable));  // trade-off
        QVERIFY(!objectiveDominates(V{0.9, std::nullopt}, V{0.1, 0.1}, UnknownPolicy::Incomparable));
        QVERIFY(!objectiveDominates(V{0.1, 0.1}, V{0.9, std::nullopt}, UnknownPolicy::Incomparable));
        QVERIFY(objectiveDominates(V{0.1, 0.1}, V{0.0, std::nullopt}, UnknownPolicy::Pessimistic));
        QVERIFY(!objectiveDominates(V{0.1, std::nullopt}, V{0.1, std::nullopt}, UnknownPolicy::Pessimistic));
    }
    void handBuiltFronts() {
        std::vector<RankCandidate> c = {cand("A", {0.9, 0.1}), cand("B", {0.5, 0.5}), cand("C", {0.1, 0.9}),
                                        cand("D", {0.4, 0.4}), cand("E", {0.8, 0.05}), cand("F", {0.3, 0.3})};
        auto r = rankCandidates(c, opts2());
        QVERIFY(r.ok());
        QCOMPARE(r.value().fronts.size(), std::size_t(3));
        QCOMPARE(r.value().fronts[0], (std::vector<std::size_t>{0, 1, 2}));
        QCOMPARE(r.value().fronts[1], (std::vector<std::size_t>{3, 4}));
        QCOMPARE(r.value().fronts[2], (std::vector<std::size_t>{5}));
        QCOMPARE(byId(r.value(), "F").front, 2);
        QCOMPARE(byId(r.value(), "F").dominatedBy, std::size_t(2));  // B and D; A, C and E trade off with F
    }
    void bruteForceFrontsSynthetic() {
        auto c = syntheticRankingCandidates();
        QCOMPARE(c.size(), std::size_t(240));
        for (auto pol : {UnknownPolicy::Incomparable, UnknownPolicy::Pessimistic}) {
            RankingOptions o;
            o.objectives = syntheticRankingObjectives();
            o.unknownPolicy = pol;
            auto r = rankCandidates(c, o).value();
            QCOMPARE(r.policy, pol);
            std::vector<std::vector<std::optional<double>>> v(c.size());
            std::vector<int> front(c.size(), -1);
            for (const auto& x : r.ranked) { v[x.index] = x.objectiveValues; front[x.index] = x.front; }
            int unknownCount = 0;
            for (const auto& row : v) for (const auto& x : row) unknownCount += !x;
            QVERIFY(unknownCount > 20);  // about 10% of 720 values
            for (std::size_t i = 0; i < c.size(); ++i) {
                QVERIFY(front[i] >= 0);
                std::size_t by = 0;
                bool dominatedByPrevious = front[i] == 0;
                for (std::size_t j = 0; j < c.size(); ++j) {
                    if (!dom(v[j], v[i], pol)) continue;
                    ++by;
                    QVERIFY2(front[j] < front[i], (c[j].id + " dominates " + c[i].id).c_str());
                    if (front[j] == front[i] - 1) dominatedByPrevious = true;
                }
                QVERIFY2(dominatedByPrevious, c[i].id.c_str());
                QCOMPARE(byId(r, c[i].id).dominatedBy, by);
            }
        }
    }
    void deterministic() {
        RankingOptions o;
        o.objectives = syntheticRankingObjectives();
        auto a = rankingJson(rankCandidates(syntheticRankingCandidates(), o).value(), o);
        auto b = rankingJson(rankCandidates(syntheticRankingCandidates(), o).value(), o);
        QCOMPARE(a, b);
        QVERIFY(Json::parse(a).ok());
        QCOMPARE(Json::parse(a).value()["schema"].asString(), std::string(kRankingSchemaVersion));
    }

    // ---------------- US2 ----------------
    void unknownIncomparable() {
        std::vector<RankCandidate> c = {cand("hi", {0.9, 0.9}), cand("u", {0.1, std::nullopt}), cand("lo", {0.05, 0.05})};
        auto r = rankCandidates(c, opts2()).value();
        const auto& u = byId(r, "u");
        QCOMPARE(u.front, 0);
        QCOMPARE(u.dominatedBy, std::size_t(0));
        QCOMPARE(u.unknownObjectives, (std::vector<std::string>{kB}));
        QCOMPARE(byId(r, "lo").dominatedBy, std::size_t(1));  // only "hi": "u" dominates nobody
        QCOMPARE(r.policy, UnknownPolicy::Incomparable);
        QCOMPARE(unknownPolicyName(r.policy), std::string("incomparable"));
    }
    void unknownPessimistic() {
        std::vector<RankCandidate> c = {cand("hi", {0.9, 0.9}), cand("u", {0.1, std::nullopt}), cand("lo", {0.05, 0.05})};
        auto o = opts2();
        o.unknownPolicy = UnknownPolicy::Pessimistic;
        auto r = rankCandidates(c, o).value();
        QCOMPARE(byId(r, "u").front, 1);
        QCOMPARE(byId(r, "u").dominatedBy, std::size_t(1));
        QCOMPARE(byId(r, "lo").front, 1);  // u (0.1, -1) and lo (0.05, 0.05) trade off
        QVERIFY(rankingJson(r, o).find("pessimistic") != std::string::npos);
    }
    void missingMetricIsUnknown() {
        std::vector<RankCandidate> c = {cand("full", {0.5, 0.5}), cand("short", {0.9}, {kA})};
        auto r = rankCandidates(c, opts2()).value();
        QCOMPARE(byId(r, "short").unknownObjectives, (std::vector<std::string>{kB}));
        QVERIFY(!byId(r, "short").objectiveValues[1]);
        QCOMPARE(byId(r, "short").front, 0);
    }
    void unregisteredMetricRefused() {
        RankingOptions o;
        o.objectives = {{"no.such.metric", ObjectiveSense::More}};
        auto r = rankCandidates({cand("a", {0.5})}, o);
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string("ranking.unknown_metric"));
        QVERIFY(r.error().message.find("no.such.metric") != std::string::npos);
    }
    void noObjectivesRefused() {
        QCOMPARE(rankCandidates({cand("a", {0.5})}, RankingOptions{}).error().code, std::string("ranking.no_objectives"));
    }

    // ---------------- US3 ----------------
    void preferenceScore() {
        auto o = opts2();
        o.objectives[0].weight = 3.0;
        o.objectives[1].weight = 1.0;
        auto r = rankCandidates({cand("a", {0.8, 0.4}), cand("b", {0.2, std::nullopt})}, o).value();
        QVERIFY(std::abs(*byId(r, "a").preferenceScore - (3 * 0.8 + 0.4) / 4.0) < 1e-12);
        QCOMPARE(byId(r, "a").knownWeightShare, 1.0);
        QVERIFY(std::abs(*byId(r, "b").preferenceScore - 0.2) < 1e-12);  // known objectives only
        QCOMPARE(byId(r, "b").knownWeightShare, 0.75);
        auto none = rankCandidates({cand("n", {std::nullopt, std::nullopt})}, o).value();
        QVERIFY(!none.ranked[0].preferenceScore);
        QCOMPARE(none.ranked[0].knownWeightShare, 0.0);
    }
    void weightsNeverOverrideDominance() {
        auto c = syntheticRankingCandidates();
        const std::vector<std::vector<double>> weightSets = {{1, 1, 1}, {10, 0, 0}, {0, 0, 5}, {0.1, 3, 0.5}, {0, 0, 0}};
        for (auto pol : {UnknownPolicy::Incomparable, UnknownPolicy::Pessimistic})
            for (const auto& w : weightSets) {
                RankingOptions o;
                o.objectives = syntheticRankingObjectives();
                o.unknownPolicy = pol;
                for (std::size_t i = 0; i < 3; ++i) o.objectives[i].weight = w[i];
                auto r = rankCandidates(c, o).value();
                for (std::size_t i = 0; i < r.ranked.size(); ++i) {
                    QCOMPARE(r.ranked[i].rank, i);
                    for (std::size_t j = i + 1; j < r.ranked.size(); ++j)
                        QVERIFY2(!dom(r.ranked[j].objectiveValues, r.ranked[i].objectiveValues, pol), (r.ranked[j].id + " above").c_str());
                }
            }
    }
    void orderInsideFrontScoreFirst() {
        // Research mismatch item 6: inside a front the weighted preference score decides first; crowding distance only
        // breaks score ties (then id). The diversity archive is a separate output and never reorders the ranking.
        auto o = opts2();
        auto r = rankCandidates({cand("y", {0.1, 0.9}), cand("z", {0.9, 0.1}), cand("m", {0.6, 0.55}), cand("d", {0.58, 0.45})}, o).value();
        QCOMPARE(r.fronts.size(), std::size_t(2));
        QVERIFY(std::isinf(byId(r, "y").crowding) && std::isinf(byId(r, "z").crowding));
        QVERIFY(!std::isinf(byId(r, "m").crowding));
        QVERIFY(*byId(r, "d").preferenceScore > *byId(r, "y").preferenceScore);  // d scores higher but is dominated by m
        const std::vector<std::string> order = {"m", "y", "z", "d"};
        for (std::size_t i = 0; i < order.size(); ++i) QCOMPARE(r.ranked[i].id, order[i]);
        const std::vector<std::size_t> archive = {2, 0, 1, 3};  // rank order, all far enough apart
        QCOMPARE(r.archive, archive);
        // the order is stated in the header constant and in the JSON output
        QCOMPARE(std::string(kRankingOrder), std::string("front asc, preference_score desc (none last), crowding desc, id asc"));
        QVERIFY(rankingJson(r, o).find(std::string("\"order\": \"") + kRankingOrder + "\"") != std::string::npos);
    }
    void orderingTieBreaks() {
        // same front, same score: crowding then id
        auto r = rankCandidates({cand("b", {0.5, 0.5}), cand("a", {0.5, 0.5}), cand("z", {0.9, 0.1}), cand("y", {0.1, 0.9})}, opts2()).value();
        QCOMPARE(r.fronts.size(), std::size_t(1));
        // z, y: boundary (infinite crowding); a, b inner; scores: all 0.5
        QCOMPARE(r.ranked[0].id, std::string("y"));
        QCOMPARE(r.ranked[1].id, std::string("z"));
        QCOMPARE(r.ranked[2].id, std::string("a"));
        QCOMPARE(r.ranked[3].id, std::string("b"));
        // higher score first inside a front
        auto s = rankCandidates({cand("lowscore", {0.1, 0.8}), cand("highscore", {0.6, 0.6})}, opts2()).value();
        QCOMPARE(s.ranked[0].id, std::string("highscore"));
    }
    void crowdingBoundaryInfinite() {
        auto r = rankCandidates({cand("A", {0.9, 0.1}), cand("B", {0.5, 0.5}), cand("C", {0.1, 0.9})}, opts2()).value();
        QVERIFY(std::isinf(byId(r, "A").crowding));
        QVERIFY(std::isinf(byId(r, "C").crowding));
        QVERIFY(std::abs(byId(r, "B").crowding - 1.6) < 1e-12);  // (0.9-0.1) + (0.9-0.1)
        auto j = rankingJson(r, opts2());
        QVERIFY(Json::parse(j).ok());  // infinity exported as a string, valid JSON
    }
    void badOptionsRefused() {
        auto one = std::vector<RankCandidate>{cand("a", {0.5, 0.5})};
        auto bad = [&](RankingOptions o) { auto r = rankCandidates(one, o); return !r.ok() && r.error().code == "ranking.bad_options"; };
        auto o = opts2(); o.objectives[0].weight = -1; QVERIFY(bad(o));
        o = opts2(); o.objectives[0].weight = std::numeric_limits<double>::quiet_NaN(); QVERIFY(bad(o));
        o = opts2(); o.objectives[0] = {kA, ObjectiveSense::Target, 1.0, 0.6, 0.4}; QVERIFY(bad(o));
        o = opts2(); o.objectives[0] = {kA, ObjectiveSense::Target, 1.0, -0.1, 0.4}; QVERIFY(bad(o));
        o = opts2(); o.objectives[1].metricId = kA; QVERIFY(bad(o));
        o = opts2(); o.archiveSize = 0; QVERIFY(bad(o));
        o = opts2(); o.archiveMinDistance = -0.1; QVERIFY(bad(o));
        auto dup = std::vector<RankCandidate>{cand("a", {0.5, 0.5}), cand("a", {0.1, 0.1})};
        QCOMPARE(rankCandidates(dup, opts2()).error().code, std::string("ranking.bad_options"));
    }
    void calibrationObjectives() {
        auto p = calibrateMetrics(syntheticCalibrationSet()).value();
        std::vector<std::string> ids = {"harmony.dissonance_rate", "longform.energy_arc_fit", "melody.stepwise_ratio"};
        auto obj = objectivesFromCalibration(p, "pop_rock", ids);
        for (const auto& o : obj) {
            const auto* t = findTarget(p, "pop_rock", o.metricId);
            QVERIFY(t && t->sufficient);
            QCOMPARE(o.sense, ObjectiveSense::Target);
            QCOMPARE(o.low, t->low);
            QCOMPARE(o.high, t->high);
        }
        QVERIFY(obj.size() >= 1);
        for (const auto& o : obj) QVERIFY(o.metricId != "longform.energy_arc_fit");  // insufficient for pop_rock
        QVERIFY(objectivesFromCalibration(p, "no_such_style", ids).empty());
    }

    // ---------------- US4 ----------------
    void archiveSizeAndDistance() {
        RankingOptions o;
        o.objectives = syntheticRankingObjectives();
        o.archiveSize = 6;
        o.archiveMinDistance = 0.2;
        auto r = rankCandidates(syntheticRankingCandidates(), o).value();
        QVERIFY(!r.archive.empty() && r.archive.size() <= 6);
        std::vector<std::size_t> rankOf(r.ranked.size());
        std::vector<const RankedCandidate*> at(r.ranked.size());
        for (const auto& x : r.ranked) { rankOf[x.index] = x.rank; at[x.index] = &x; }
        for (std::size_t i = 1; i < r.archive.size(); ++i) QVERIFY(rankOf[r.archive[i - 1]] < rankOf[r.archive[i]]);
        for (std::size_t i = 0; i < r.archive.size(); ++i)
            for (std::size_t j = i + 1; j < r.archive.size(); ++j) {
                const auto &a = at[r.archive[i]]->objectiveValues, &b = at[r.archive[j]]->objectiveValues;
                double s = 0; int n = 0;
                for (std::size_t k = 0; k < a.size(); ++k) if (a[k] && b[k]) { s += (*a[k] - *b[k]) * (*a[k] - *b[k]); ++n; }
                double d = n ? std::sqrt(s / n) : 1.0;
                QVERIFY(d >= 0.2);
            }
        QCOMPARE(r.archive.front(), r.ranked.front().index);  // the top-ranked candidate is always archived
    }
    void archiveSkipsDuplicates() {
        auto r = rankCandidates({cand("a", {0.5, 0.5}), cand("b", {0.5, 0.5}), cand("c", {0.9, 0.1})}, opts2()).value();
        std::set<std::string> ids;
        for (auto i : r.archive) ids.insert(std::string(1, "abc"[i]));
        QCOMPARE(r.archive.size(), std::size_t(2));
        QVERIFY(ids.count("c"));
        QVERIFY(ids.count("a") + ids.count("b") == 1);
    }
    void archiveSkipsAllUnknown() {
        auto r = rankCandidates({cand("n", {std::nullopt, std::nullopt}), cand("k", {0.5, 0.5})}, opts2()).value();
        QCOMPARE(r.archive, (std::vector<std::size_t>{1}));
    }
    void emptyAndSingle() {
        auto e = rankCandidates({}, opts2());
        QVERIFY(e.ok());
        QVERIFY(e.value().ranked.empty() && e.value().fronts.empty() && e.value().archive.empty());
        auto s = rankCandidates({cand("only", {0.3, 0.3})}, opts2()).value();
        QCOMPARE(s.ranked.size(), std::size_t(1));
        QCOMPARE(s.ranked[0].front, 0);
        QVERIFY(std::isinf(s.ranked[0].crowding));
    }
};

MG_QTEST_GUILESS_MAIN(test_ranking, TestRanking)
#include "test_ranking.moc"
