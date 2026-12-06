// MG-275 metric catalog target (written before implementation): unique ids, distinct after deduplication of
// declared high-overlap groups, per-metric field audit incl. source, and fixture coverage.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <set>

#include "../support/metric_reference_fixtures.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_catalog.h"

using namespace mg;
using namespace mg::analysis;

namespace {
MetricSpec spec(const std::string& id, const std::string& overlap = "independent") {
    MetricSpec s;
    s.id = id;
    s.family = "test";
    s.formula = "f";
    s.units = "u";
    s.direction = "more of x";
    s.scope = "song";
    s.confidence = "c";
    s.unknownWhen = "never";
    s.overlap = overlap;
    s.fixture = "fx";
    s.source = "original implementation";
    s.card = {"estimates: more of x", EvidenceStatus::Unchecked, "no validity check recorded", "none recorded", kMetricInterpretation};  // MG-646
    return s;
}
bool hasProblem(const MetricCatalogSummary& s, const std::string& needle) {
    return std::any_of(s.incomplete.begin(), s.incomplete.end(), [&](const std::string& p) { return p.find(needle) != std::string::npos; });
}
}  // namespace

class TestMetricCatalog : public QObject {
    Q_OBJECT
private slots:
    // ---------------- US1 ----------------
    void uniqueAndDistinctCounts() {
        auto s = metricCatalogSummary();
        QCOMPARE(s.registered, metricRegistry().size());
        QCOMPARE(s.uniqueIds, metricCount());
        QVERIFY(s.uniqueIds >= 110);
        QCOMPARE(s.baseline, kBaselineMetricCount);
        std::size_t merged = 0;
        for (const auto& g : s.mergedClusters) merged += g.size() - 1;
        QCOMPARE(s.distinctAfterDedup, s.uniqueIds - merged);
        QVERIFY2(s.distinctAfterDedup >= kMetricCatalogTarget, std::to_string(s.distinctAfterDedup).c_str());
        QVERIFY(s.meetsTarget);
        const std::set<std::set<std::string>> expected = {{"harmony.scale_alignment", "harmony.chromaticism"},
                                                          {"harmony.cadence_strength", "longform.final_resolution"},
                                                          {"melody.contour_variety", "interval.contour_reversal_rate"},
                                                          {"rhythm.syncopation", "rhythm.meter_coherence"}};
        for (const auto& g : expected) {
            bool found = false;
            for (const auto& c : s.mergedClusters) found |= std::set<std::string>(c.begin(), c.end()) == g;
            QVERIFY2(found, g.begin()->c_str());
        }
        std::size_t kinds = 0, fams = 0;
        for (const auto& [k, n] : s.perKind) kinds += n;
        for (const auto& [k, n] : s.perFamily) fams += n;
        QCOMPARE(kinds, s.uniqueIds);
        QCOMPARE(fams, s.uniqueIds);
        QVERIFY(s.perKind.count("descriptor") && s.perKind.count("conformance"));
    }
    void shortfallDetected() {
        std::vector<MetricSpec> specs = metricRegistry();
        // MG-623: remove just enough independent metrics to fall one below the target (7 before the song family).
        const int need = int(metricCatalogSummary().distinctAfterDedup) - int(kMetricCatalogTarget) + 1;
        QVERIFY(need >= 7);
        int removed = 0;
        for (auto it = specs.begin(); it != specs.end() && removed < need;) {
            if (it->overlap == "independent" && !it->baseline) { it = specs.erase(it); ++removed; } else ++it;
        }
        // MG-756: then shared-input metrics (they never merge, so each removal lowers the distinct count by one).
        for (auto it = specs.begin(); it != specs.end() && removed < need;) {
            if (it->overlap.rfind("shared-input", 0) == 0 && !it->baseline) { it = specs.erase(it); ++removed; } else ++it;
        }
        QCOMPARE(removed, need);
        auto s = summarizeCatalog(specs);
        QCOMPARE(s.distinctAfterDedup, metricCatalogSummary().distinctAfterDedup - std::size_t(need));
        QVERIFY(s.distinctAfterDedup < kMetricCatalogTarget);
        QVERIFY(!s.meetsTarget);
    }
    void duplicateIdCountedOnce() {
        auto s = summarizeCatalog({spec("a.x"), spec("a.y"), spec("a.x")});
        QCOMPARE(s.registered, std::size_t(3));
        QCOMPARE(s.uniqueIds, std::size_t(2));
        QCOMPARE(s.distinctAfterDedup, std::size_t(2));
        QVERIFY(hasProblem(s, "a.x: duplicate id"));
    }
    void transitiveMerge() {
        auto s = summarizeCatalog({spec("a.a", "high-overlap: a.b"), spec("a.b", "high-overlap: a.c"), spec("a.c"), spec("a.d", "shared-input: a.a")});
        QCOMPARE(s.uniqueIds, std::size_t(4));
        QCOMPARE(s.distinctAfterDedup, std::size_t(2));  // {a,b,c} and {d}: shared-input does not merge
        QCOMPARE(s.mergedClusters.size(), std::size_t(1));
        QCOMPARE(s.mergedClusters[0], (std::vector<std::string>{"a.a", "a.b", "a.c"}));
        QVERIFY(s.incomplete.empty());
    }
    void emptyRegistry() {
        auto s = summarizeCatalog({});
        QCOMPARE(s.uniqueIds, std::size_t(0));
        QCOMPARE(s.distinctAfterDedup, std::size_t(0));
        QVERIFY(!s.meetsTarget);
    }

    // ---------------- US2 ----------------
    void everyFieldPresent() {
        auto s = metricCatalogSummary();
        for (const auto& p : s.incomplete) qWarning("%s", p.c_str());
        QVERIFY(s.incomplete.empty());
        for (const auto& m : metricRegistry()) {
            QVERIFY2(!m.source.empty(), m.id.c_str());
            QVERIFY2(m.source.find("S0") != std::string::npos || m.source.find("original") != std::string::npos, m.id.c_str());
            QVERIFY2(m.direction.find("better") == std::string::npos, m.id.c_str());
        }
    }
    void fieldGapsReported() {
        auto a = spec("g.formula"); a.formula.clear();
        auto b = spec("g.source"); b.source.clear();
        auto c = spec("g.better"); c.direction = "higher is better";
        auto d = spec("g.range"); d.targetLow = 0.8; d.targetHigh = 0.2;
        auto e = spec("g.partner", "high-overlap: no.such");
        auto f = spec("g.class", "related: g.formula");
        auto s = summarizeCatalog({a, b, c, d, e, f});
        QVERIFY(hasProblem(s, "g.formula: missing formula"));
        QVERIFY(hasProblem(s, "g.source: missing source"));
        QVERIFY(hasProblem(s, "g.better: direction claims better"));
        QVERIFY(hasProblem(s, "g.range: bad target range"));
        QVERIFY(hasProblem(s, "g.partner: unknown overlap partner no.such"));
        QVERIFY(hasProblem(s, "g.class: bad overlap class"));
        QVERIFY(!s.meetsTarget);
    }
    void exportsCarrySource() {
        auto j = Json::parse(registryJson());
        QVERIFY(j.ok());
        QCOMPARE(std::size_t(j.value()["distinct_after_dedup"].asInt()), metricCatalogSummary().distinctAfterDedup);
        for (const auto& m : j.value()["metrics"].asArray()) QVERIFY(!m["source"].asString().empty());
        auto md = registryMarkdown();
        QVERIFY(md.find("| source |") != std::string::npos);
        QVERIFY(md.find("## Catalog target") != std::string::npos);
        QVERIFY(md.find("not claims of quality") != std::string::npos);
        QVERIFY(md.find("distinct after deduplication") != std::string::npos);
    }

    // ---------------- US3 ----------------
    // Analytic checks for baseline metrics previously exercised only through the frozen baseline oracle.
    void baselineOnlyMetricsAnalytic() {
        auto c = testfx::fxBase(4);
        Track lead = testfx::fxTrack(c, TrackRole::Lead, 0), bass = testfx::fxTrack(c, TrackRole::Bass, 1), pad = testfx::fxTrack(c, TrackRole::Pad, 2);
        for (int i = 0; i < 16; ++i) testfx::fxNote(c, lead, i * 480, 400, 72 + (i % 4), 90);
        for (int b = 0; b < 4; ++b) testfx::fxNote(c, bass, b * 1920, 1800, 36, 90);
        c.tracks = {lead, bass, pad};  // pad declared but silent
        std::map<std::string, MetricValue> v;
        for (const auto& m : computeAllMetrics(c)) v[m.id] = m;
        QVERIFY(!v["arrangement.instrumentation_coverage"].unknown);
        QVERIFY(std::abs(v["arrangement.instrumentation_coverage"].value - 2.0 / 3.0) < 1e-12);  // 2 of 3 tracks play
        QVERIFY(!v["rhythm.density_consistency"].unknown);
        QCOMPARE(v["rhythm.density_consistency"].value, 1.0);  // 5 onsets in every bar: CV 0
    }
    void everyMetricKnownOnSomeFixture() {
        std::set<std::string> known;
        auto collect = [&](const std::vector<MetricValue>& v) { for (const auto& m : v) if (!m.unknown) known.insert(m.id); };
        for (const auto& [name, c] : testfx::metricReferenceFixtures()) {
            collect(computeSymbolicMetrics(c));
            collect(computeAudioPreviewDescriptors(c));
        }
        for (const auto& r : syntheticCalibrationSet()) collect(computeSymbolicMetrics(r.composition));
        {  // MG-623: the song family needs chorus sections and a planned energy curve, absent from the frozen fixtures
            auto c = testfx::fxBase(16);
            c.sections = {{"v1", "verse", 0, 4, 0.3, 0.5, false}, {"c1", "chorus", 4, 4, 0.7, 0.5, false},
                          {"v2", "verse", 8, 4, 0.4, 0.5, false}, {"c2", "chorus", 12, 4, 0.9, 0.5, false}};
            Track lead = testfx::fxTrack(c, TrackRole::Lead, 0);
            const int tune[] = {60, 62, 64, 65, 67, 65, 64, 62};
            for (int b = 0; b < 16; ++b)
                for (int i = 0; i < 4; ++i) testfx::fxNote(c, lead, b * 1920 + i * 480, 400, tune[(b * 4 + i) % 8] + (b / 4 % 2 ? 0 : 12), 70 + b);
            c.tracks = {lead};
            collect(computeSongDescriptors(c));
        }
        for (const auto& m : metricRegistry()) QVERIFY2(known.count(m.id), m.id.c_str());
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_catalog, TestMetricCatalog)
#include "test_metric_catalog.moc"
