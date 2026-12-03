// MG-268 expressive descriptors: known dynamics, articulation, tempo and phrase-end fixtures and missing-data
// handling (worked values in comments). Written before the implementation. 4/4, PPQ 480.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <functional>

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
const char* kIds[] = {"expressive.velocity_contour_correlation", "expressive.dynamic_range", "expressive.articulation_ratio",
                      "expressive.tempo_deviation", "expressive.phrase_end_lengthening", "expressive.accent_consistency"};
const char* kVelocityIds[] = {"expressive.velocity_contour_correlation", "expressive.dynamic_range", "expressive.accent_consistency"};

Composition base() {
    Composition c;
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    return c;
}
// One Lead track of notes (start, duration, pitch, velocity).
struct N { Tick s; Tick d; int p; int v; };
Composition lead(const std::vector<N>& notes) {
    auto c = base();
    Track t = fxTrack(c, TrackRole::Lead, 0);
    for (const auto& n : notes) fxNote(c, t, n.s, n.d, n.p, n.v);
    c.tracks.push_back(t);
    return c;
}
// Quarter notes over `bars` bars with velocity(bar, beat).
Composition quarters(int bars, const std::function<int(int, int)>& vel, int pitch = 72) {
    std::vector<N> v;
    for (int b = 0; b < bars; ++b)
        for (int q = 0; q < 4; ++q) v.push_back({Tick(b) * 1920 + q * 480, 480, pitch + q, vel(b, q)});
    return lead(v);
}
// Phrases of four notes (three of 240 ticks, the last `lastDur`), separated by one-beat rests.
Composition phrases(int count, Tick lastDur, int velocity = 90) {
    std::vector<N> v;
    Tick at = 0;
    for (int ph = 0; ph < count; ++ph) {
        for (int k = 0; k < 4; ++k) v.push_back({at + k * 240, k == 3 ? lastDur : 240, 60 + k, velocity});
        at += 720 + lastDur + 480;
    }
    return lead(v);
}
}  // namespace

class TestMetricExpressive : public QObject {
    Q_OBJECT
private slots:
    void registered() {
        for (const char* id : kIds) {
            auto* s = findMetricSpec(id);
            QVERIFY2(s, id);
            QCOMPARE(s->family, std::string("expressive"));
            QCOMPARE(int(s->category), int(MetricCategory::Expression));
            QCOMPARE(int(s->kind), int(MetricKind::Descriptor));
            QVERIFY2(s->direction.find("better") == std::string::npos, id);
        }
        QCOMPARE(std::count_if(metricRegistry().begin(), metricRegistry().end(), [](const MetricSpec& s) { return s.family == "expressive"; }), std::ptrdiff_t(6));
        QVERIFY(metricCount() >= 100);
        auto c = quarters(3, [](int b, int) { return 60 + 20 * b; });
        auto ext = computeExtendedMetrics(c);
        auto e = computeExpressiveDescriptors(c);
        QCOMPARE(e.size(), std::size_t(6));
        for (std::size_t i = 0; i < e.size(); ++i) {
            QCOMPARE(e[i].id, std::string(kIds[i]));
            QCOMPARE(get(ext, kIds[i])->raw, e[i].raw);
        }
    }
    void contourCorrelation() {
        const int p[] = {60, 64, 67, 72, 67, 64, 60};
        std::vector<N> up, down;
        for (int i = 0; i < 7; ++i) {
            up.push_back({Tick(i) * 480, 480, p[i], p[i]});
            down.push_back({Tick(i) * 480, 480, p[i], 132 - p[i]});
        }
        auto u = computeExtendedMetrics(lead(up));
        QVERIFY(near(raw(u, "expressive.velocity_contour_correlation"), 1.0));
        QVERIFY(near(get(u, "expressive.velocity_contour_correlation")->value, 1.0));
        auto d = computeExtendedMetrics(lead(down));
        QVERIFY(near(raw(d, "expressive.velocity_contour_correlation"), -1.0));
        QVERIFY(near(get(d, "expressive.velocity_contour_correlation")->value, 0.0));
        // a repeated pitch has no contour
        std::vector<N> flat;
        for (int i = 0; i < 6; ++i) flat.push_back({Tick(i) * 480, 480, 67, 60 + 10 * i});
        QVERIFY(unknown(computeExtendedMetrics(lead(flat)), "expressive.velocity_contour_correlation"));
    }
    void dynamicRange() {
        // bars at 60, 80, 100 -> 40 velocity steps
        auto cresc = computeExtendedMetrics(quarters(3, [](int b, int) { return 60 + 20 * b; }));
        QVERIFY(near(raw(cresc, "expressive.dynamic_range"), 40.0));
        QVERIFY(near(get(cresc, "expressive.dynamic_range")->value, 40.0 / 127));
        // alternating 40/120 every note: every bar averages 80 -> 0
        auto alt = computeAllMetrics(quarters(3, [](int, int q) { return q % 2 ? 120 : 40; }));
        QCOMPARE(raw(alt, "expressive.dynamic_range"), 0.0);
        QVERIFY(near(get(alt, "expression.velocity_range")->value, 80.0 / 127));  // note-level spread is wide
        // a single bar has no bar-to-bar range
        QVERIFY(unknown(computeExtendedMetrics(quarters(1, [](int, int q) { return 60 + 10 * q; })), "expressive.dynamic_range"));
    }
    void accentConsistency() {
        // the same accent pattern 60 120 60 120 in every bar: position explains all variance -> 1
        auto same = computeExtendedMetrics(quarters(4, [](int, int q) { return q % 2 ? 120 : 60; }));
        QVERIFY(near(raw(same, "expressive.accent_consistency"), 1.0));
        // the pattern swaps every other bar: every position averages 90 -> 0
        auto swapped = computeExtendedMetrics(quarters(4, [](int b, int q) { return (q + b) % 2 ? 120 : 60; }));
        QVERIFY(near(raw(swapped, "expressive.accent_consistency"), 0.0));
        // half-way: positions 60/120 in three bars of four, the fourth bar flat 90
        // per position: values (60,60,60,90) mean 67.5 or (120,120,120,90) mean 112.5; within SS = 4 x 675 = 2700;
        // grand mean 90, total SS = 12 x 900 + 4 x 0 = 10800 -> 1 - 2700/10800 = 0.75
        auto mixed = computeExtendedMetrics(quarters(4, [](int b, int q) { return b == 3 ? 90 : (q % 2 ? 120 : 60); }));
        QVERIFY(near(raw(mixed, "expressive.accent_consistency"), 0.75));
    }
    void articulation() {
        auto stacc = [](Tick d) {
            std::vector<N> v;
            for (int i = 0; i < 8; ++i) v.push_back({Tick(i) * 480, d, 60 + i, 90});
            return computeAllMetrics(lead(v));
        };
        auto s = stacc(240);
        QVERIFY(near(raw(s, "expressive.articulation_ratio"), 0.5));
        QCOMPARE(get(s, "expression.articulation_variety")->value, 0.0);  // uniform staccato: no variety
        QVERIFY(near(raw(stacc(480), "expressive.articulation_ratio"), 1.0));
        QVERIFY(near(raw(stacc(600), "expressive.articulation_ratio"), 1.0));  // overlap capped at legato
        // a chord's notes share one onset: each is compared with the next distinct onset of its track
        auto ch = lead({{0, 240, 60, 90}, {0, 240, 64, 90}, {480, 480, 62, 90}});
        QVERIFY(near(raw(computeExtendedMetrics(ch), "expressive.articulation_ratio"), 0.5));
    }
    void tempoDeviation() {
        // 32 quarter notes (0..15360); 120 BPM to tick 7680, then 96 (exact 625000 us): mean 108, deviation 12/108 = 1/9
        auto c = quarters(8, [](int, int) { return 90; });
        c.timeMap.setTempo(7680, 96);
        auto m = computeExtendedMetrics(c);
        QVERIFY(near(raw(m, "expressive.tempo_deviation"), 1.0 / 9));
        QVERIFY(near(get(m, "expressive.tempo_deviation")->value, 1.0 / 9 / 0.2));
        // a single declared tempo is steady, not missing
        auto steady = computeExtendedMetrics(quarters(8, [](int, int) { return 90; }));
        QCOMPARE(raw(steady, "expressive.tempo_deviation"), 0.0);
        // tempo changes after the last note do not count
        auto late = quarters(2, [](int, int) { return 90; });
        late.timeMap.setTempo(100000, 60);
        QCOMPARE(raw(computeExtendedMetrics(late), "expressive.tempo_deviation"), 0.0);
    }
    void phraseEndLengthening() {
        QVERIFY(near(raw(computeExtendedMetrics(phrases(3, 480)), "expressive.phrase_end_lengthening"), 2.0));
        QVERIFY(near(raw(computeExtendedMetrics(phrases(3, 240)), "expressive.phrase_end_lengthening"), 1.0));
        QVERIFY(near(get(computeExtendedMetrics(phrases(3, 480)), "expressive.phrase_end_lengthening")->value, 0.5));
        // phrases of two notes are too short
        QVERIFY(unknown(computeExtendedMetrics(lead({{0, 240, 60, 90}, {240, 240, 62, 90}, {1200, 240, 64, 90}, {1440, 240, 65, 90}})),
                        "expressive.phrase_end_lengthening"));
    }
    void missingData() {
        // constant velocity (step-sequenced): no dynamics recorded -> the three velocity-based descriptors are unknown
        auto flat = phrases(3, 480, 100);
        auto m = computeExtendedMetrics(flat);
        for (const char* id : kVelocityIds) {
            QVERIFY2(unknown(m, id), id);
            QVERIFY2(get(m, id)->explanation.find("constant velocity") != std::string::npos, id);
        }
        QVERIFY(near(raw(m, "expressive.phrase_end_lengthening"), 2.0));
        QVERIFY(!unknown(m, "expressive.articulation_ratio"));
        QCOMPARE(raw(m, "expressive.tempo_deviation"), 0.0);
        for (const char* id : kIds) QVERIFY2(unknown(computeExtendedMetrics(fxEmpty()), id), id);
        // drums only: no melody or pitched notes, but drum accents vary by position (110 on the downbeat, 80 elsewhere)
        auto d = computeExtendedMetrics(fxDrumsOnly());
        for (const char* id : {"expressive.velocity_contour_correlation", "expressive.dynamic_range", "expressive.articulation_ratio", "expressive.phrase_end_lengthening"})
            QVERIFY2(unknown(d, id), id);
        QVERIFY(near(raw(d, "expressive.accent_consistency"), 1.0));
        QCOMPARE(raw(d, "expressive.tempo_deviation"), 0.0);
    }
    void accentPositionsPerMeter() {
        // bars 0-1 in 3/4 (1440 ticks): 120 on the downbeat, 60 on beats 2-3; bars 2-3 in 4/4: 60 on the downbeat,
        // 120 on beats 2-4. Positions include the meter, so every position is constant -> 1 (a meter-blind slot 0
        // would mix 120 and 60).
        auto c = base();
        c.timeMap.setMeter(0, 3, 4);
        c.timeMap.setMeter(2, 4, 4);
        Track t = fxTrack(c, TrackRole::Lead, 0);
        for (int b = 0; b < 2; ++b)
            for (int q = 0; q < 3; ++q) fxNote(c, t, Tick(b) * 1440 + q * 480, 480, 60 + q, q == 0 ? 120 : 60);
        for (int b = 0; b < 2; ++b)
            for (int q = 0; q < 4; ++q) fxNote(c, t, 2880 + Tick(b) * 1920 + q * 480, 480, 60 + q, q == 0 ? 60 : 120);
        c.tracks.push_back(t);
        QVERIFY(near(raw(computeExtendedMetrics(c), "expressive.accent_consistency"), 1.0));
    }
    void distinctFromBaseline() {
        // consistent accents on the off-beat eighths: the meter-based correlation is negative, consistency is 1
        std::vector<N> v;
        for (int i = 0; i < 16; ++i) v.push_back({Tick(i) * 240, 240, 60 + (i % 5), i % 2 ? 120 : 60});
        auto m = computeAllMetrics(lead(v));
        QVERIFY(raw(m, "rhythm.metric_accent_alignment") < 0);
        QVERIFY(near(raw(m, "expressive.accent_consistency"), 1.0));
        // velocity_arc follows a fixed 4-bar sine; a pitch-following crescendo over 7 notes is contour 1
        QVERIFY(get(m, "expression.velocity_arc") != nullptr);
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_expressive, TestMetricExpressive)
#include "test_metric_expressive.moc"
