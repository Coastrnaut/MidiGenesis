// MG-259 interval descriptors: exact toy-melody oracles (arithmetic shown), documented monophonic policy,
// non-redundancy against the baseline melody metrics and unknown handling. Written before the implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>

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
double val(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && !m->unknown ? m->value : -1.0; }
bool unknown(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && m->unknown; }
const char* kIds[] = {"interval.mean_abs", "interval.leap_ratio", "interval.contour_reversal_rate", "interval.longest_repeat", "interval.gap_fill",
                      "interval.transition_entropy"};
Composition melody(std::initializer_list<int> pitches, TrackRole role = TrackRole::Lead) {
    auto c = fxBase(4);
    Track t = fxTrack(c, role, 0);
    int i = 0;
    for (int p : pitches) { fxNote(c, t, i * 480, 440, p); ++i; }
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestMetricInterval : public QObject {
    Q_OBJECT
private slots:
    void registered() {
        for (const char* id : kIds) {
            auto* s = findMetricSpec(id);
            QVERIFY2(s, id);
            QCOMPARE(s->family, std::string("interval"));
            QVERIFY(s->scope.find("top note per onset") != std::string::npos);  // monophonic policy documented
        }
        QCOMPARE(std::count_if(metricRegistry().begin(), metricRegistry().end(), [](const MetricSpec& s) { return s.family == "interval"; }), std::ptrdiff_t(6));
        QVERIFY(metricCount() >= kBaselineMetricCount + 12);
    }
    void toyMelodyExact() {
        // 60 62 64 60 67 65 63 63 62 60 -> iv = +2 +2 -4 +7 -2 -2 0 -1 -2 (9 intervals)
        auto m = computeExtendedMetrics(melody({60, 62, 64, 60, 67, 65, 63, 63, 62, 60}));
        // mean |iv| = (2+2+4+7+2+2+0+1+2)/9 = 22/9 = 2.444 semitones; normalized 22/108
        QVERIFY(std::abs(raw(m, "interval.mean_abs") - 22.0 / 9) < 1e-12);
        QVERIFY(std::abs(val(m, "interval.mean_abs") - 22.0 / 108) < 1e-12);
        // leaps |iv| >= 5: only +7 -> 1/9
        QVERIFY(std::abs(raw(m, "interval.leap_ratio") - 1.0 / 9) < 1e-12);
        // non-zero signs + + - + - - - - : reversals at 2->-4, -4->7, 7->-2 = 3 over 7 steps
        QVERIFY(std::abs(raw(m, "interval.contour_reversal_rate") - 3.0 / 7) < 1e-12);
        // longest non-overlapping repeat: only single intervals recur (2 at 0,1; -2 at 4,5,8) -> 1; normalized 1/floor(9/2) = 1/4
        QCOMPARE(raw(m, "interval.longest_repeat"), 1.0);
        QVERIFY(std::abs(val(m, "interval.longest_repeat") - 0.25) < 1e-12);
        // gap fill: leap +7, contrary motion -2 (cum 2), -2 (cum 4 >= 3.5) -> filled; 1/1
        QCOMPARE(raw(m, "interval.gap_fill"), 1.0);
        // transition pairs: (2,2) (2,-4) (-4,7) (7,-2) (-2,-2) (-2,0) (0,-1) (-1,-2)
        // given 2: {2,-4} 1 bit (weight 2/8); given -2: {-2,0} 1 bit (weight 2/8); others certain -> 0.5 bits
        QVERIFY(std::abs(raw(m, "interval.transition_entropy") - 0.5) < 1e-12);
        QVERIFY(std::abs(val(m, "interval.transition_entropy") - 0.5 / std::log2(25.0)) < 1e-12);
        QVERIFY(std::abs(get(m, "interval.mean_abs")->confidence - 9.0 / 64) < 1e-15);
    }
    void longestRepeatMotif() {
        // motif 60 62 64 62 x3: iv = 2 2 -2 -2 2 2 -2 -2 2 2 -2 (11); "2 2 -2 -2" at 0 and 4 -> 4 (longer candidates overlap)
        auto m = computeExtendedMetrics(melody({60, 62, 64, 62, 60, 62, 64, 62, 60, 62, 64, 62}));
        QCOMPARE(raw(m, "interval.longest_repeat"), 4.0);
        QVERIFY(std::abs(val(m, "interval.longest_repeat") - 4.0 / 5) < 1e-12);  // floor(11/2) = 5
        // transposing the second statement keeps intervals: still 4
        auto t = computeExtendedMetrics(melody({60, 62, 64, 62, 65, 67, 69, 67, 60, 62, 64, 62}));
        QVERIFY(raw(t, "interval.longest_repeat") >= 3.0);
    }
    void distinctFromBaseline() {
        // contour reversals hidden by repeated notes: 60 62 62 60 60 62 62 60 -> iv +2 0 -2 0 +2 0 -2
        // baseline melody.contour_variety counts only adjacent sign changes -> 0; new rate: +2 -2 +2 -2 -> 3/3 = 1
        auto c = melody({60, 62, 62, 60, 60, 62, 62, 60});
        auto all = computeAllMetrics(c);
        QCOMPARE(val(all, "melody.contour_variety"), 0.0);
        QCOMPARE(raw(all, "interval.contour_reversal_rate"), 1.0);
        // gap fill vs baseline leap_recovery: leap +7 then -3 -3 (no step, but fills) -> baseline 0, gap fill 1
        auto a = computeAllMetrics(melody({60, 67, 64, 61, 61, 61}));
        QCOMPARE(val(a, "melody.leap_recovery"), 0.0);
        QCOMPARE(raw(a, "interval.gap_fill"), 1.0);
        // leap +7 then -1 +5: baseline recovered (contrary step), gap fill not (max contrary 1 < 3.5)
        auto b = computeAllMetrics(melody({60, 67, 66, 71, 71, 71}));
        QCOMPARE(val(b, "melody.leap_recovery"), 0.5);  // leaps > 4: +7 (recovered by -1) and +5 (followed by 0) -> 1/2
        QCOMPARE(raw(b, "interval.gap_fill"), 0.0);     // +7: contrary 1 then -4 -> never 3.5; +5: 0, 0 -> never 2.5
        // no leaps: since MG-3527 (mg.metrics.v2) the baseline says unknown too (legacy 1.0 stays stored); so does the new metric
        auto s = computeAllMetrics(melody({60, 62, 64, 65, 67, 65, 64, 62}));
        QVERIFY(unknown(s, "melody.leap_recovery"));
        QVERIFY(unknown(s, "interval.gap_fill"));
    }
    void monophonicPolicy() {
        // Lead with three-note chords: only the top note per onset forms the line (72 74 76 74 -> iv 2 2 -2)
        auto c = fxBase(2);
        Track t = fxTrack(c, TrackRole::Lead, 0);
        const int top[] = {72, 74, 76, 74};
        for (int i = 0; i < 4; ++i) for (int d : {0, -4, -7}) fxNote(c, t, i * 480, 440, top[i] + d);
        c.tracks.push_back(t);
        auto m = computeExtendedMetrics(c);
        QVERIFY(std::abs(raw(m, "interval.mean_abs") - 2.0) < 1e-12);
        // without a Lead track the highest-mean pitched track is the melody (a bass below is ignored)
        auto d = fxBase(2);
        Track hi = fxTrack(d, TrackRole::Strings, 0), lo = fxTrack(d, TrackRole::Bass, 1);
        for (int i = 0; i < 4; ++i) { fxNote(d, hi, i * 480, 440, 80 + 5 * (i % 2)); fxNote(d, lo, i * 480, 440, 40 + i); }
        d.tracks.push_back(lo); d.tracks.push_back(hi);
        QVERIFY(std::abs(raw(computeExtendedMetrics(d), "interval.mean_abs") - 5.0) < 1e-12);
    }
    void transpositionInvariance() {
        auto c = fxCMajorSong();
        auto m0 = computeExtendedMetrics(c);
        for (auto& t : c.tracks) for (auto& n : t.notes) n.pitch += 5;
        auto m1 = computeExtendedMetrics(c);
        for (const char* id : kIds) QVERIFY2(std::abs(raw(m0, id) - raw(m1, id)) < 1e-12, id);
    }
    void unknownHandling() {
        for (const Composition& c : {fxEmpty(), fxDrumsOnly(), fxSingleNote()}) {
            auto m = computeExtendedMetrics(c);
            for (const char* id : kIds) {
                QVERIFY2(unknown(m, id), id);
                QCOMPARE(get(m, id)->confidence, 0.0);
            }
        }
        // two notes: one interval -> magnitude metrics known, sequence metrics unknown
        auto two = computeExtendedMetrics(melody({60, 67}));
        QCOMPARE(raw(two, "interval.mean_abs"), 7.0);
        QCOMPARE(raw(two, "interval.leap_ratio"), 1.0);
        QVERIFY(unknown(two, "interval.contour_reversal_rate"));
        QVERIFY(unknown(two, "interval.longest_repeat"));
        QVERIFY(unknown(two, "interval.gap_fill"));  // the leap is the last interval
        QVERIFY(unknown(two, "interval.transition_entropy"));
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_interval, TestMetricInterval)
#include "test_metric_interval.moc"
