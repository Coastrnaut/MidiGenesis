// MG-266 form and recurrence metrics: AABA vs shuffled controls, transposed repeats, phrase lengths, the
// quadratic cap and unknowns (worked values in comments). Written before the implementation.
// 4/4, PPQ 480: a sixteenth = 120 ticks, a bar = 1920 ticks.
#include "mg_test_main.h"
#include <QtTest>

#include <QElapsedTimer>
#include <algorithm>
#include <cmath>
#include <utility>

#include "../support/metric_reference_fixtures.h"
#include "midigenesis/analysis/metric_registry.h"

using namespace mg;
using namespace mg::analysis;
using namespace mg::testfx;

namespace {
const MetricValue* get(const std::vector<MetricValue>& v, const std::string& id) {
    for (auto& m : v) if (m.id == id) return &m;
    return nullptr;
}
double raw(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && !m->unknown ? m->raw : -1.0; }
bool unknown(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && m->unknown; }
bool near(double a, double b, double eps = 1e-12) { return std::abs(a - b) < eps; }
const char* kIds[] = {"form.self_similarity_mean", "form.repeated_block_coverage", "form.section_contrast", "form.motif_recurrence",
                      "form.boundary_novelty", "form.phrase_length_entropy"};

// Bar types. A_k: (slot, pitch above the bar's lowest pitch) = (0,0) (4,4) (8,7) + (12, 9+k);
// B_k: (2,0) (6,3) (10,5) + (14, 7+k). Different bars of one type share 3 of 5 elements (similarity 0.6),
// A and B share none (0).
using BarId = std::pair<char, int>;
void addBar(Composition& c, Track& t, int bar, BarId id, int base, Tick barTicks = 1920) {
    const Tick b0 = Tick(bar) * barTicks;
    if (id.first == 'a') {
        for (auto [slot, rel] : {std::pair{0, 0}, std::pair{4, 4}, std::pair{8, 7}, std::pair{12, 9 + id.second}}) fxNote(c, t, b0 + slot * 120, 120, base + rel);
    } else {
        for (auto [slot, rel] : {std::pair{2, 0}, std::pair{6, 3}, std::pair{10, 5}, std::pair{14, 7 + id.second}}) fxNote(c, t, b0 + slot * 120, 120, base + rel);
    }
}
Composition song(const std::vector<BarId>& bars, bool sections = true, int transposeSecondA = 0, int beatsPerBar = 4) {
    Composition c;
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    if (beatsPerBar != 4) c.timeMap.setMeter(0, beatsPerBar, 4);
    Track t = fxTrack(c, TrackRole::Lead, 0);
    for (int i = 0; i < int(bars.size()); ++i) {
        const auto& id = bars[std::size_t(i)];
        const int base = id.first == 'a' ? 60 + (i >= 4 && i < 8 ? transposeSecondA : 0) : 62;
        addBar(c, t, i, id, base, Tick(beatsPerBar) * 480);
    }
    c.tracks.push_back(t);
    if (sections)
        for (int s = 0; s < int(bars.size()) / 4; ++s) c.sections.push_back({"s" + std::to_string(s), "verse", s * 4, 4, 0.5, 0.5, false});
    return c;
}
std::vector<BarId> aaba() {
    std::vector<BarId> v;
    for (char sec : {'a', 'a', 'b', 'a'})
        for (int k = 0; k < 4; ++k) v.push_back({sec, k});
    return v;
}
// Same 16 bars, fixed order without any repeated adjacent pair.
std::vector<BarId> shuffled() {
    return {{'a', 0}, {'b', 0}, {'a', 0}, {'a', 3}, {'b', 3}, {'b', 1}, {'a', 1}, {'a', 3},
            {'a', 2}, {'a', 3}, {'a', 1}, {'a', 2}, {'a', 0}, {'b', 2}, {'a', 2}, {'a', 1}};
}
// Lead phrases of the given lengths in quarter notes, separated by one-beat rests.
Composition phrases(std::initializer_list<int> lengths) {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track t = fxTrack(c, TrackRole::Lead, 0);
    Tick at = 0;
    int p = 0;
    for (int len : lengths) {
        for (int q = 0; q < len; ++q) fxNote(c, t, at + q * 480, 480, 60 + (p++ % 12));
        at += Tick(len) * 480 + 480;
    }
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestMetricForm : public QObject {
    Q_OBJECT
private slots:
    void registered() {
        for (const char* id : kIds) {
            auto* s = findMetricSpec(id);
            QVERIFY2(s, id);
            QCOMPARE(s->family, std::string("form"));
            QCOMPARE(int(s->category), int(MetricCategory::LongForm));
            QCOMPARE(int(s->kind), int(MetricKind::Descriptor));
            QVERIFY2(s->direction.find("better") == std::string::npos, id);
        }
        QCOMPARE(std::count_if(metricRegistry().begin(), metricRegistry().end(), [](const MetricSpec& s) { return s.family == "form"; }), std::ptrdiff_t(6));
        QVERIFY(metricCount() >= kBaselineMetricCount + 53);
        auto ext = computeExtendedMetrics(song(aaba()));
        auto f = computeFormDescriptors(song(aaba()));
        QCOMPARE(f.size(), std::size_t(6));
        for (std::size_t i = 0; i < f.size(); ++i) {
            QCOMPARE(f[i].id, std::string(kIds[i]));
            QCOMPARE(get(ext, kIds[i])->raw, f[i].raw);
        }
    }
    void aabaVsShuffled() {
        // AABA: 12 equal-bar pairs (1) + 54 A-A (0.6) + 6 B-B (0.6) of 120 pairs -> 48/120 = 0.4
        // blocks: A1=A2 (lag 4), A2=A3 (lag 8), A1=A3 (lag 12), 4 bars each -> 12 of 16 bars covered
        // recurrence: every A bar has an identical copy, B bars only reach 0.6 -> 12/16
        auto a = computeExtendedMetrics(song(aaba()));
        QVERIFY(near(raw(a, "form.self_similarity_mean"), 0.4));
        QVERIFY(near(raw(a, "form.repeated_block_coverage"), 0.75));
        QVERIFY(near(raw(a, "form.motif_recurrence"), 0.75));
        auto s = computeExtendedMetrics(song(shuffled()));
        QVERIFY(near(raw(s, "form.self_similarity_mean"), 0.4));   // order-free
        QVERIFY(near(raw(s, "form.motif_recurrence"), 0.75));      // order-free
        QCOMPARE(raw(s, "form.repeated_block_coverage"), 0.0);     // no repeated run of two bars
        auto m = formSelfSimilarityMatrix(song(aaba()));
        QCOMPARE(m.size(), std::size_t(16));
        QVERIFY(near(m[0][1], 0.6) && near(m[0][4], 1.0) && near(m[0][8], 0.0) && near(m[3][3], 1.0));
    }
    void transpositionInvariant() {
        // second A section a perfect fourth higher: every value unchanged
        auto t = computeExtendedMetrics(song(aaba(), true, 5));
        auto a = computeExtendedMetrics(song(aaba()));
        for (const char* id : kIds) QCOMPARE(get(t, id)->unknown ? -2.0 : get(t, id)->raw, get(a, id)->unknown ? -2.0 : get(a, id)->raw);
        QVERIFY(near(raw(t, "form.repeated_block_coverage"), 0.75));
    }
    void identicalRun() {
        // A A A A (identical bars): lag 2 run of 2 -> a repeated two-bar block covering all four bars
        auto c = song({{'a', 0}, {'a', 0}, {'a', 0}, {'a', 0}}, false);
        auto m = computeExtendedMetrics(c);
        QCOMPARE(raw(m, "form.repeated_block_coverage"), 1.0);
        QCOMPARE(raw(m, "form.self_similarity_mean"), 1.0);
        QCOMPARE(raw(m, "form.motif_recurrence"), 1.0);
        // two identical bars only: lag 1 run 1 -> no block
        QCOMPARE(raw(computeExtendedMetrics(song({{'a', 0}, {'a', 0}}, false)), "form.repeated_block_coverage"), 0.0);
    }
    void sectionsAndNovelty() {
        // consecutive sections A|A 1 - (4 x 1 + 12 x 0.6)/16 = 0.3, A|B 1, B|A 1 -> 2.3/3
        // novelty N(i) = mean within-side pairs - mean cross pairs: bar 4 (A|A) 0, bar 8 (A|B) 0.6, bar 12 (B|A) 0.6
        auto a = computeExtendedMetrics(song(aaba()));
        QVERIFY(near(raw(a, "form.section_contrast"), 2.3 / 3));
        QVERIFY(near(raw(a, "form.boundary_novelty"), 0.4));
        QVERIFY(near(get(a, "form.boundary_novelty")->value, 0.7));
        auto curve = formNoveltyCurve(song(aaba()));
        QCOMPARE(curve.size(), std::size_t(13));  // boundaries 2..14
        for (auto [bar, n] : curve) {
            if (bar == 4) QVERIFY(near(n, 0.0));
            if (bar == 8 || bar == 12) QVERIFY(near(n, 0.6));
        }
        // shuffled with the same declared sections: 0.6, -0.1, 0 -> 1/6
        QVERIFY(near(raw(computeExtendedMetrics(song(shuffled())), "form.boundary_novelty"), 1.0 / 6));
    }
    void phraseLengthDistribution() {
        auto even = phrases({4, 4, 4, 4});
        auto l = phraseLengths(even);
        QCOMPARE(l.size(), std::size_t(4));
        for (double x : l) QCOMPARE(x, 4.0);
        QCOMPARE(raw(computeExtendedMetrics(even), "form.phrase_length_entropy"), 0.0);
        // 4 4 8 2: p = 1/2, 1/4, 1/4 -> 1.5 bits
        auto mixed = computeExtendedMetrics(phrases({4, 4, 8, 2}));
        QVERIFY(near(raw(mixed, "form.phrase_length_entropy"), 1.5));
        QVERIFY(near(get(mixed, "form.phrase_length_entropy")->value, 0.5));
        // a rest shorter than a beat does not split a phrase
        Composition c;
        c.timeMap.setTempo(0, 120);
        Track t = fxTrack(c, TrackRole::Lead, 0);
        fxNote(c, t, 0, 480, 60);
        fxNote(c, t, 959, 480, 62);  // 479-tick rest
        c.tracks.push_back(t);
        QCOMPARE(phraseLengths(c).size(), std::size_t(1));
    }
    void quadraticCap() {
        std::vector<BarId> many;
        for (int i = 0; i < 2000; ++i) many.push_back({'a', i % 4});
        auto c = song(many, false);
        QElapsedTimer timer;
        timer.start();
        auto m = computeFormDescriptors(c);
        auto mat = formSelfSimilarityMatrix(c);
        QVERIFY(timer.elapsed() < 1000);
        QCOMPARE(mat.size(), std::size_t(kFormMaxBars));
        QCOMPARE(mat[0].size(), std::size_t(kFormMaxBars));
        QVERIFY(get(m, "form.self_similarity_mean")->explanation.find("first 256 bars") != std::string::npos);
        QVERIFY(near(raw(m, "form.repeated_block_coverage"), 1.0));
    }
    void unknownHandling() {
        for (const char* id : kIds) QVERIFY2(unknown(computeExtendedMetrics(fxEmpty()), id), id);
        QVERIFY(formSelfSimilarityMatrix(fxEmpty()).empty());
        auto one = computeExtendedMetrics(fxSingleNote());
        for (const char* id : kIds) QVERIFY2(unknown(one, id), id);
        auto drums = computeExtendedMetrics(fxDrumsOnly());
        for (const char* id : kIds) QVERIFY2(unknown(drums, id), id);
        auto nosec = computeExtendedMetrics(song(aaba(), false));
        QVERIFY(unknown(nosec, "form.section_contrast"));
        QVERIFY(unknown(nosec, "form.boundary_novelty"));
        QVERIFY(!unknown(nosec, "form.self_similarity_mean"));
        QVERIFY(get(nosec, "form.boundary_novelty")->explanation.rfind("unknown:", 0) == 0);
    }
    void sectionOrderAndOverlap() {
        // sections declared in reverse order are evaluated in start-bar order
        auto r = song(aaba());
        std::reverse(r.sections.begin(), r.sections.end());
        QVERIFY(near(raw(computeExtendedMetrics(r), "form.section_contrast"), 2.3 / 3));
        // overlapping sections [0,4) and [2,6) of AABA: bars a0..a3 vs a2 a3 a0 a1 -> 1 - (4 x 1 + 12 x 0.6)/16 = 0.3;
        // boundary 2: within (0.6 + 0.6)/2, cross 0.6 -> 0
        auto o = song(aaba(), false);
        o.sections = {{"x", "verse", 0, 4, 0.5, 0.5, false}, {"y", "verse", 2, 4, 0.5, 0.5, false}};
        auto m = computeExtendedMetrics(o);
        QVERIFY(near(raw(m, "form.section_contrast"), 0.3));
        QVERIFY(near(raw(m, "form.boundary_novelty"), 0.0));
    }
    void swingTempoMeterInvariance() {
        auto ref = computeFormDescriptors(song(aaba()));
        auto sw = song(aaba());
        sw.metadata["analysis.swing"] = "0.6667";
        sw.timeMap.setTempo(3840, 90);
        auto five = song(aaba(), true, 0, 5);  // same material in 5/4 bars
        for (const auto& other : {computeFormDescriptors(sw), computeFormDescriptors(five)})
            for (std::size_t i = 0; i < ref.size(); ++i) {
                QCOMPARE(other[i].unknown, ref[i].unknown);
                QVERIFY2(near(other[i].raw, ref[i].raw), kIds[i]);
            }
    }
    void distinctFromBaseline() {
        // X Y X' Y' with X', Y' transposed up a fifth: no exact one-bar repeat, but a transposed two-bar block
        Composition c;
        c.key = {0, "major"};
        c.timeMap.setTempo(0, 120);
        Track t = fxTrack(c, TrackRole::Lead, 0);
        addBar(c, t, 0, {'a', 0}, 60);
        addBar(c, t, 1, {'b', 0}, 62);
        addBar(c, t, 2, {'a', 0}, 67);
        addBar(c, t, 3, {'b', 0}, 69);
        c.tracks.push_back(t);
        auto m = computeAllMetrics(c);
        QVERIFY(!unknown(m, "longform.repetition_balance"));
        QCOMPARE(get(m, "longform.repetition_balance")->value, 0.0);
        QCOMPARE(raw(m, "form.repeated_block_coverage"), 1.0);
        // two sections with equal density but unrelated material: density contrast 0, material contrast 1
        auto s = song({{'a', 0}, {'a', 1}, {'b', 0}, {'b', 1}}, false);
        s.sections = {{"x", "verse", 0, 2, 0.5, 0.5, false}, {"y", "chorus", 2, 2, 0.5, 0.5, false}};
        auto sm = computeAllMetrics(s);
        QCOMPARE(get(sm, "arrangement.section_contrast")->value, 0.0);
        QCOMPARE(raw(sm, "form.section_contrast"), 1.0);
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_form, TestMetricForm)
#include "test_metric_form.moc"
