// MG-287 metric validity study (written before the implementation). No human rating exists: every rating here is a
// synthetic test value (provenance "synthetic-test") and every report on such data says it is not human evidence.
// Hand values: Spearman/Kendall from their definitions; Krippendorff alpha identities. Fixtures: the MG-273 original
// synthetic reference set.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>

#include "midigenesis/analysis/metric_validity.h"
#include "midigenesis/core/random.h"

using namespace mg;
using namespace mg::validity;

namespace {
std::vector<std::optional<double>> opt(const std::vector<double>& v) { return {v.begin(), v.end()}; }

Json benchCell(const std::string& arm, const std::string& prompt, std::int64_t seed, std::optional<double> o1, double o3) {
    Json c = Json::object();
    c["arm"] = arm;
    c["prompt"] = prompt;
    c["seed"] = seed;
    c["status"] = "ok";
    Json o = Json::object();
    o["O1"] = o1 ? Json(*o1) : Json(nullptr);
    o["O3"] = o3;
    c["outcomes"] = o;
    return c;
}
}  // namespace

class TestMetricValidity : public QObject {
    Q_OBJECT
private slots:
    void correlationsByHand() {
        QVERIFY(std::abs(*spearman({1, 2, 3, 4, 5}, {2, 1, 4, 3, 5}) - 0.8) < 1e-12);
        QVERIFY(std::abs(*kendallTauB({1, 2, 3, 4, 5}, {2, 1, 4, 3, 5}) - 0.6) < 1e-12);
        // ties: x = 1, 2, 2, 3 (mid-ranks 1, 2.5, 2.5, 4)
        QVERIFY(std::abs(*spearman({1, 2, 2, 3}, {1, 2, 3, 4}) - 4.5 / std::sqrt(22.5)) < 1e-12);
        QVERIFY(std::abs(*kendallTauB({1, 2, 2, 3}, {1, 2, 3, 4}) - 5.0 / std::sqrt(30.0)) < 1e-12);
        QVERIFY(std::abs(*spearman({1, 2, 3}, {3, 2, 1}) + 1.0) < 1e-12);
        // undefined, never 0 by default
        QVERIFY(!spearman({1, 1, 1, 1}, {1, 2, 3, 4}));
        QVERIFY(!kendallTauB({1, 2, 3}, {5, 5, 5}));
        QVERIFY(!spearman({1, 2}, {1, 2}));
        QVERIFY(!spearman({1, 2, 3}, {1, 2}));
        const auto mr = midRanks({10, 20, 20, 5});
        QCOMPARE(mr, (std::vector<double>{2, 3.5, 3.5, 1}));
    }
    void correlateExcludesUnknown() {
        auto c = correlate({1.0, 2.0, std::nullopt, 4.0, 5.0}, {1.0, 3.0, 2.0, std::nullopt, 6.0}, 500, 1, 500);
        QCOMPARE(c.n, 3);
        QCOMPARE(c.excluded, 2);
        QVERIFY(c.defined);
        auto u = correlate(opt({1, 1, 1, 1}), opt({1, 2, 3, 4}), 100, 1, 100);
        QVERIFY(!u.defined);
        QVERIFY(!u.note.empty());
        auto a = correlate(opt({1, 2, 3, 4, 5, 6, 7, 8}), opt({2, 1, 3, 5, 4, 6, 8, 7}), 1000, 7, 1000);
        auto b = correlate(opt({1, 2, 3, 4, 5, 6, 7, 8}), opt({2, 1, 3, 5, 4, 6, 8, 7}), 1000, 7, 1000);
        QCOMPARE(a.rhoLow, b.rhoLow);
        QCOMPARE(a.pPermutation, b.pPermutation);
        QVERIFY(a.rhoLow <= a.rho && a.rho <= a.rhoHigh);
        QVERIFY(a.pPermutation < 0.05);
    }
    void syntheticRecoveryAndNull() {
        // SC-002 on synthetic data (not human data)
        int recovered = 0, covered = 0;
        for (int rep = 0; rep < 100; ++rep) {
            RandomStream rng(100 + static_cast<std::uint64_t>(rep));
            std::vector<std::optional<double>> m, rel, ind;
            for (int i = 0; i < 30; ++i) {
                const double x = rng.uniform();
                m.push_back(x);
                rel.push_back(std::clamp(std::round(1 + 6 * x + rng.gaussian(0, 1.0)), 1.0, 7.0));
                ind.push_back(std::clamp(std::round(rng.uniform(1, 7)), 1.0, 7.0));
            }
            auto r = correlate(m, rel, 400, 9, 1);
            if (r.defined && r.rho > 0 && r.rhoLow > 0) ++recovered;
            auto z = correlate(m, ind, 400, 9, 1);
            if (z.defined && z.rhoLow <= 0 && z.rhoHigh >= 0) ++covered;
        }
        QVERIFY2(recovered >= 95, std::to_string(recovered).c_str());
        QVERIFY2(covered >= 85, std::to_string(covered).c_str());
    }
    void krippendorff() {
        using V = std::vector<std::optional<double>>;
        // identical raters -> 1
        QCOMPARE(*krippendorffAlpha({V{1, 2, 3, 4, 5}, V{1, 2, 3, 4, 5}}, Level::Interval), 1.0);
        QCOMPARE(*krippendorffAlpha({V{1, 2, 3, 4, 5}, V{1, 2, 3, 4, 5}, V{1, 2, 3, std::nullopt, 5}}, Level::Ordinal), 1.0);
        // no variation at all -> undefined
        QVERIFY(!krippendorffAlpha({V{3, 3, 3}, V{3, 3, 3}}, Level::Interval));
        // fewer than 2 pairable units -> undefined
        QVERIFY(!krippendorffAlpha({V{1, std::nullopt}, V{2, 5}}, Level::Interval));
        // independent synthetic raters -> near 0
        RandomStream rng(3);
        std::vector<V> m(5, V(80));
        for (auto& row : m) for (auto& v : row) v = static_cast<double>(rng.range(1, 7));
        QVERIFY(std::abs(*krippendorffAlpha(m, Level::Interval)) < 0.1);
        QVERIFY(std::abs(*krippendorffAlpha(m, Level::Ordinal)) < 0.1);
        // systematic disagreement -> negative
        QVERIFY(*krippendorffAlpha({V{1, 7, 1, 7}, V{7, 1, 7, 1}}, Level::Interval) < 0);
    }
    void humanValiditySyntheticOnly() {
        study::SyntheticSpec s;
        s.arms = {"A0", "A1"};
        s.armShift["A1"] = 2.0;
        s.raters = 4;
        auto data = study::synthesize(s);
        MetricTable t;
        for (const auto& r : data.records) {
            auto& row = t[stimulusKey(r.arm, r.promptId, r.seed)];
            row["harmony.cadence_coverage"] = r.arm == "A1" ? 0.8 : 0.2;   // tracks the synthetic arm shift
            row["interval.gap_fill"] = std::nullopt;                       // unknown everywhere
        }
        HumanValidityConfig cfg;
        cfg.metrics = {"harmony.cadence_coverage", "interval.gap_fill"};
        cfg.scales = {"R1"};
        cfg.resamples = 300;
        cfg.permutations = 300;
        auto h = metricHumanValidity(data, t, cfg);
        QVERIFY(h.ok());
        QVERIFY(!h.value().humanEvidence);
        QCOMPARE(h.value().label, std::string(study::kSyntheticLabel));
        QCOMPARE(h.value().rows.size(), std::size_t(2));
        QVERIFY(h.value().rows[0].c.defined && h.value().rows[0].c.rho > 0.5);
        QVERIFY(!h.value().rows[1].c.defined);
        QCOMPARE(h.value().reliability.size(), std::size_t(2));   // interval + ordinal for R1
        QVERIFY(h.value().reliability[0].alpha.has_value());
        QVERIFY(humanValidityToJson(h.value()).dump().find("not human evidence") != std::string::npos);
        cfg.scales = {"U1"};
        QCOMPARE(metricHumanValidity(data, t, cfg).error().code, std::string("validity.bad_input"));
        QCOMPARE(metricHumanValidity(study::RatingData{"synthetic-test", {}, {}}, t, {}).error().code, std::string("validity.bad_input"));
    }
    void degradeKeepsRhythm() {
        const auto refs = analysis::syntheticCalibrationSet();
        const auto& c = refs.front().composition;
        auto d = degrade(c, 5);
        QCOMPARE(d.tracks.size(), c.tracks.size());
        bool changed = false;
        for (std::size_t t = 0; t < c.tracks.size(); ++t) {
            QCOMPARE(d.tracks[t].notes.size(), c.tracks[t].notes.size());
            std::vector<int> a, b;
            for (std::size_t i = 0; i < c.tracks[t].notes.size(); ++i) {
                QCOMPARE(d.tracks[t].notes[i].start, c.tracks[t].notes[i].start);
                QCOMPARE(d.tracks[t].notes[i].velocity, c.tracks[t].notes[i].velocity);
                a.push_back(c.tracks[t].notes[i].pitch);
                b.push_back(d.tracks[t].notes[i].pitch);
                changed = changed || a.back() != b.back();
            }
            std::sort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            QCOMPARE(a, b);   // same multiset of pitches
        }
        QVERIFY(changed);
        QCOMPARE(degrade(c, 5).tracks.front().notes.front().pitch, d.tracks.front().notes.front().pitch);
    }
    void noHumanChecksSmall() {
        auto refs = analysis::syntheticCalibrationSet();
        refs.resize(3);
        auto inv = invarianceChecks(refs);
        QCOMPARE(inv.size(), studiedMetrics().size() * 2);
        for (const auto& r : inv) QVERIFY(r.expectation == "invariant" || r.expectation == "near-invariant");
        auto kg = knownGroups(refs, 11);
        QCOMPARE(kg.size(), studiedMetrics().size());
        for (const auto& r : kg) {
            QVERIFY(r.expectation == "lower" || r.expectation == "unchanged");
            QVERIFY(r.verdict == "pass" || r.verdict == "fail" || r.verdict == "inconclusive");
        }
        auto g1 = gamingProbe(refs, 4, 3);
        auto g2 = gamingProbe(refs, 4, 3);
        QCOMPARE(g1.size(), studiedMetrics().size());
        for (std::size_t i = 0; i < g1.size(); ++i) {
            QCOMPARE(g1[i].meanTargetGain, g2[i].meanTargetGain);
            QVERIFY(g1[i].meanTargetGain >= 0.0);
            QVERIFY(g1[i].flag == "gameable" || g1[i].flag == "inflatable" || g1[i].flag == "resistant");
        }
    }
    void rankStabilityOnConstructedReport() {
        Json rep = Json::object();
        Json cells = Json::array();
        for (int p = 0; p < 8; ++p)
            for (std::int64_t seed : {1, 2, 3}) {
                const std::string id = "Q" + std::to_string(p);
                cells.push(benchCell("A0", id, seed, 0.3, 0.2 + 0.01 * p));
                cells.push(benchCell("A1", id, seed, std::nullopt, 0.6 + 0.01 * p));
            }
        rep["cells"] = cells;
        auto rows = rankStability(rep, 200, 5);
        QCOMPARE(rows.size(), std::size_t(5));
        for (const auto& r : rows) {
            if (r.outcome == "O3") {
                QCOMPARE(r.status, std::string("run"));
                QCOMPARE(r.ranking, (std::vector<std::string>{"A1", "A0"}));
                QCOMPARE(*r.meanSeedTau, 1.0);
                QCOMPARE(*r.bootstrapAgreement, 1.0);
            } else {
                QVERIFY(r.status.rfind("not run", 0) == 0);   // O1 has one arm with values; O2, O4, O5 none
            }
        }
        QVERIFY(rankStability(Json::object(), 10, 1).front().status.rfind("not run", 0) == 0);
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_validity, TestMetricValidity)
#include "test_metric_validity.moc"
