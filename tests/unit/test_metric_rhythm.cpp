// MG-263 rhythmic descriptors: known rhythm fixtures across meters and swing (worked values in comments),
// disagreement with the baseline rhythm metrics, tempo invariance and unknown handling. Written before the
// implementation. Grid unit = one sixteenth = 120 ticks at PPQ 480.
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
const char* kIds[] = {"rhythm.onset_entropy", "rhythm.ioi_median", "rhythm.duration_entropy", "rhythm.lhl_syncopation", "rhythm.pattern_similarity",
                      "rhythm.metric_accent_alignment"};

Composition meterComp(int num = 4, int den = 4) {
    Composition c;
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    c.timeMap.setMeter(0, num, den);
    return c;
}
// One Lead track with notes at the given global sixteenth slots (duration one sixteenth, velocity 90).
Composition onsetsAt(std::initializer_list<int> s, int num = 4, int den = 4) {
    auto c = meterComp(num, den);
    Track t = fxTrack(c, TrackRole::Lead, 0);
    for (int g : s) fxNote(c, t, Tick(g) * 120, 120, 72);
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestMetricRhythm : public QObject {
    Q_OBJECT
private slots:
    void registered() {
        for (const char* id : kIds) {
            auto* s = findMetricSpec(id);
            QVERIFY2(s, id);
            QCOMPARE(s->family, std::string("rhythm.ext"));
            QCOMPARE(int(s->category), int(MetricCategory::Rhythm));
            QCOMPARE(int(s->kind), int(MetricKind::Descriptor));
        }
        QCOMPARE(std::count_if(metricRegistry().begin(), metricRegistry().end(), [](const MetricSpec& s) { return s.family == "rhythm.ext"; }), std::ptrdiff_t(6));
        QVERIFY(metricCount() >= kBaselineMetricCount + 35);
    }
    void metricLevels() {
        // 4/4: bar 0, half bar 1, beats 2, eighths 3, sixteenths 4
        const int l44[] = {0, 4, 3, 4, 2, 4, 3, 4, 1, 4, 3, 4, 2, 4, 3, 4};
        for (int s = 0; s < 16; ++s) QCOMPARE(metricLevel(4, 4, s), l44[s]);
        QCOMPARE(metricLevel(4, 4, 16), -1);
        QCOMPARE(metricLevel(4, 4, -1), -1);
        // 3/4: beats 1, eighths 2, sixteenths 3
        QCOMPARE(metricLevel(3, 4, 0), 0);
        QCOMPARE(metricLevel(3, 4, 4), 1);
        QCOMPARE(metricLevel(3, 4, 8), 1);
        QCOMPARE(metricLevel(3, 4, 2), 2);
        QCOMPARE(metricLevel(3, 4, 1), 3);
        QCOMPARE(metricLevel(3, 4, 12), -1);
        // 6/8 compound: dotted beat 1, eighths 2, sixteenths 3
        QCOMPARE(metricLevel(6, 8, 6), 1);
        QCOMPARE(metricLevel(6, 8, 2), 2);
        QCOMPARE(metricLevel(6, 8, 4), 2);
        QCOMPARE(metricLevel(6, 8, 8), 2);
        QCOMPARE(metricLevel(6, 8, 1), 3);
        // 12/8: four dotted beats
        QCOMPARE(metricLevel(12, 8, 6), 1);
        QCOMPARE(metricLevel(12, 8, 12), 1);
        QCOMPARE(metricLevel(12, 8, 2), 2);
        // 7/8 additive: equal eighth pulses 1, sixteenths 2
        QCOMPARE(metricLevel(7, 8, 2), 1);
        QCOMPARE(metricLevel(7, 8, 1), 2);
        QCOMPARE(metricLevel(7, 8, 14), -1);
        // 5/4: beats 1, eighths 2, sixteenths 3
        QCOMPARE(metricLevel(5, 4, 4), 1);
        QCOMPARE(metricLevel(5, 4, 2), 2);
        // 2/2: half 1, quarters 2, eighths 3, sixteenths 4
        QCOMPARE(metricLevel(2, 2, 8), 1);
        QCOMPARE(metricLevel(2, 2, 4), 2);
        QCOMPARE(metricLevel(2, 2, 1), 4);
        // unsupported meters
        QCOMPARE(metricLevel(4, 3, 0), -1);
        QCOMPARE(metricLevel(0, 4, 0), -1);
    }
    void lhlSyncopationAcrossMeters() {
        // straight eighths in 4/4: every rest position between onsets is weaker -> 0
        QCOMPARE(raw(computeExtendedMetrics(onsetsAt({0, 2, 4, 6, 8, 10, 12, 14})), "rhythm.lhl_syncopation"), 0.0);
        // off-beat eighths over two bars (slots 2 6 10 14 18 22 26 30, level 3 each):
        // (2,6) beat at 4: +1; (6,10) half bar at 8: +2; (10,14) beat 12: +1; (14,18) downbeat 16: +3; then +1 +2 +1
        // -> 11 / 7 pairs. The baseline per-note syncopation sees 1 - 0.5 for every note.
        auto off = computeAllMetrics(onsetsAt({2, 6, 10, 14, 18, 22, 26, 30}));
        QVERIFY(std::abs(raw(off, "rhythm.lhl_syncopation") - 11.0 / 7) < 1e-12);
        QVERIFY(std::abs(val(off, "rhythm.lhl_syncopation") - 11.0 / 28) < 1e-12);
        QVERIFY(std::abs(val(off, "rhythm.syncopation") - 0.5) < 1e-12);
        QVERIFY(std::abs(get(off, "rhythm.lhl_syncopation")->confidence - 7.0 / 64) < 1e-15);
        // 3/4 (12 sixteenths per bar), slots 2 6 10 | 14 18 22 (eighth off-beats, level 2):
        // (2,6) beat 4: +1; (6,10) beat 8: +1; (10,14) downbeat 12: +2; +1; +1 -> 6/5
        QVERIFY(std::abs(raw(computeExtendedMetrics(onsetsAt({2, 6, 10, 14, 18, 22}, 3, 4)), "rhythm.lhl_syncopation") - 1.2) < 1e-12);
        // the same onsets (every 4 sixteenths) in 3/4 and 6/8:
        // 3/4: onsets on beats, rests weaker -> 0; 6/8: (4,8) passes the dotted beat at 6 (level 1 vs 2): +1 -> 1/3
        QCOMPARE(raw(computeExtendedMetrics(onsetsAt({0, 4, 8, 12}, 3, 4)), "rhythm.lhl_syncopation"), 0.0);
        QVERIFY(std::abs(raw(computeExtendedMetrics(onsetsAt({0, 4, 8, 12}, 6, 8)), "rhythm.lhl_syncopation") - 1.0 / 3) < 1e-12);
    }
    void metricAccentAlignment() {
        // one 4/4 bar, drum track, every note velocity 90: kick+hat on beats 1 and 3, hat alone on 2 and 4.
        // accents 180 90 180 90 vs strength (-level) 0 -2 -1 -2:
        // deviations a: 45 -45 45 -45 ; s: 1.25 -0.75 0.25 -0.75 ; r = 1.5 / sqrt(2.75) = 0.9045340
        // baseline accent alignment: all notes on the beat -> neutral 0.5
        auto c = meterComp();
        Track d = fxTrack(c, TrackRole::Drums, 9);
        for (int b = 0; b < 4; ++b) {
            fxNote(c, d, b * 480, 120, 42, 90);
            if (b % 2 == 0) fxNote(c, d, b * 480, 120, 36, 90);
        }
        c.tracks.push_back(d);
        auto m = computeAllMetrics(c);
        QVERIFY(std::abs(raw(m, "rhythm.metric_accent_alignment") - 1.5 / std::sqrt(2.75)) < 1e-12);
        QVERIFY(std::abs(raw(m, "rhythm.metric_accent_alignment") - 0.904534) < 1e-6);
        QVERIFY(std::abs(val(m, "rhythm.metric_accent_alignment") - (1.5 / std::sqrt(2.75) + 1) / 2) < 1e-12);
        // MG-3527 (mg.metrics.v2): all onsets on the beat, so accent alignment is unknown (legacy 0.5 stays stored)
        QVERIFY(unknown(m, "rhythm.accent_alignment"));
    }
    void onsetEntropy() {
        // quarters in one bar: four equiprobable slots -> 2 bits, normalized 2 / log2(16) = 0.5; a second identical bar changes nothing
        auto m = computeExtendedMetrics(onsetsAt({0, 4, 8, 12}));
        QVERIFY(std::abs(raw(m, "rhythm.onset_entropy") - 2.0) < 1e-12);
        QVERIFY(std::abs(val(m, "rhythm.onset_entropy") - 0.5) < 1e-12);
        QVERIFY(std::abs(raw(computeExtendedMetrics(onsetsAt({0, 4, 8, 12, 16, 20, 24, 28})), "rhythm.onset_entropy") - 2.0) < 1e-12);
        // 3/4 eighths: six slots -> log2(6), normalized by log2(12)
        auto e = computeExtendedMetrics(onsetsAt({0, 2, 4, 6, 8, 10}, 3, 4));
        QVERIFY(std::abs(raw(e, "rhythm.onset_entropy") - std::log2(6.0)) < 1e-12);
        QVERIFY(std::abs(val(e, "rhythm.onset_entropy") - std::log2(6.0) / std::log2(12.0)) < 1e-12);
    }
    void interOnsetHistogramAndMedian() {
        auto c = onsetsAt({0, 2, 4, 6, 8, 10, 12, 14});
        auto h = interOnsetHistogram(c, RhythmSettings{});
        QCOMPARE(h.size(), std::size_t(1));
        QCOMPARE(h.at(2), 7);
        auto m = computeExtendedMetrics(c);
        QVERIFY(std::abs(raw(m, "rhythm.ioi_median") - 0.5) < 1e-12);
        QVERIFY(std::abs(val(m, "rhythm.ioi_median") - 0.125) < 1e-12);
        // even count: IOIs 1 and 3 -> median (1 + 3) / 2 = 2 sixteenths = 0.5 quarter notes;
        // baseline rhythm.diversity is about spread, not location: equal for {2 x 2} vs {4 x 2}
        QVERIFY(std::abs(raw(computeExtendedMetrics(onsetsAt({0, 1, 4})), "rhythm.ioi_median") - 0.5) < 1e-12);
        auto a = computeAllMetrics(onsetsAt({0, 2, 4})), b = computeAllMetrics(onsetsAt({0, 4, 8}));
        QCOMPARE(val(a, "rhythm.diversity"), val(b, "rhythm.diversity"));
        QVERIFY(std::abs(raw(a, "rhythm.ioi_median") - 0.5) < 1e-12);
        QVERIFY(std::abs(raw(b, "rhythm.ioi_median") - 1.0) < 1e-12);
    }
    void durationEntropy() {
        // durations 1, 2, 2, 4 sixteenths -> p = 1/4, 1/2, 1/4 -> 1.5 bits, normalized 1.5 / 6
        auto c = meterComp();
        Track t = fxTrack(c, TrackRole::Lead, 0);
        fxNote(c, t, 0, 120, 60);
        fxNote(c, t, 480, 240, 62);
        fxNote(c, t, 960, 240, 64);
        fxNote(c, t, 1440, 480, 65);
        c.tracks.push_back(t);
        auto m = computeExtendedMetrics(c);
        QVERIFY(std::abs(raw(m, "rhythm.duration_entropy") - 1.5) < 1e-12);
        QVERIFY(std::abs(val(m, "rhythm.duration_entropy") - 0.25) < 1e-12);
    }
    void patternSimilarity() {
        // bars A A B A, A = quarters {0,4,8,12}, B = eighths {0,2,...,14}: Hamming(A,B) = 4 -> 0.75.
        // pairs: three A-A (1.0) and three A-B (0.75) -> 5.25 / 6 = 0.875.
        // baseline groove consistency (consecutive Jaccard): 1, 0.5, 0.5 -> 2/3
        auto m = computeAllMetrics(onsetsAt({0, 4, 8, 12, 16, 20, 24, 28, 32, 34, 36, 38, 40, 42, 44, 46, 48, 52, 56, 60}));
        QVERIFY(std::abs(raw(m, "rhythm.pattern_similarity") - 0.875) < 1e-12);
        QVERIFY(std::abs(val(m, "rhythm.groove_consistency") - 2.0 / 3) < 1e-12);
        QVERIFY(std::abs(get(m, "rhythm.pattern_similarity")->confidence - 4.0 / 16) < 1e-15);
    }
    void tempoInvariance() {
        auto c = fxSyncopatedExpressive();
        auto d = c;
        d.timeMap.setTempo(0, 73);
        d.timeMap.setTempo(1920, 151);
        auto a = computeExtendedMetrics(c), b = computeExtendedMetrics(d);
        for (const char* id : kIds) {
            QCOMPARE(unknown(a, id), unknown(b, id));
            QCOMPARE(raw(a, id), raw(b, id));
        }
        QVERIFY(!unknown(a, "rhythm.lhl_syncopation"));
    }
    void swingDeclaredAndUndeclared() {
        // two bars of eighths: straight (off-beats at +240) vs 2:1 swing (off-beats at +320), all durations 100 ticks
        auto build = [](Tick off) {
            auto c = meterComp();
            Track t = fxTrack(c, TrackRole::Lead, 0);
            for (int q = 0; q < 8; ++q) {
                fxNote(c, t, q * 480, 100, 72, 100);
                fxNote(c, t, q * 480 + off, 100, 74, 70);
            }
            c.tracks.push_back(t);
            return c;
        };
        auto straight = computeExtendedMetrics(build(240));
        auto swungComp = build(320);
        // declared exactly (settings) and via metadata (rounded decimal): identical to straight on all six
        auto declared = computeRhythmDescriptors(swungComp, RhythmSettings{2.0 / 3.0});
        swungComp.metadata["analysis.swing"] = "0.6667";
        QVERIFY(std::abs(rhythmSettingsFrom(swungComp).swing - 0.6667) < 1e-12);
        auto viaMeta = computeExtendedMetrics(swungComp);
        for (const char* id : kIds) {
            QCOMPARE(unknown(straight, id), unknown(declared, id));
            QCOMPARE(raw(straight, id), raw(declared, id));
            QCOMPARE(raw(straight, id), raw(viaMeta, id));
        }
        // undeclared: off-beats at 320 ticks quantize to the 3rd sixteenth -> IOIs 3,1,3,1,... -> {1: 7, 3: 8}
        swungComp.metadata.clear();
        auto h = interOnsetHistogram(swungComp, rhythmSettingsFrom(swungComp));
        QCOMPARE(h.size(), std::size_t(2));
        QCOMPARE(h.at(3), 8);
        QCOMPARE(h.at(1), 7);
        // one bar only: 1,1,1,3,3,3,3 -> median 3 sixteenths = 0.75 quarter notes
        auto oneBar = meterComp();
        Track t = fxTrack(oneBar, TrackRole::Lead, 0);
        for (int q = 0; q < 4; ++q) { fxNote(oneBar, t, q * 480, 100, 72); fxNote(oneBar, t, q * 480 + 320, 100, 74); }
        oneBar.tracks.push_back(t);
        auto h1 = interOnsetHistogram(oneBar, RhythmSettings{});
        QCOMPARE(h1.at(1), 3);
        QCOMPARE(h1.at(3), 4);
        QVERIFY(std::abs(raw(computeExtendedMetrics(oneBar), "rhythm.ioi_median") - 0.75) < 1e-12);
        // invalid declarations are ignored
        for (const char* bad : {"abc", "1.5", "0", "-0.2", "1"}) {
            oneBar.metadata["analysis.swing"] = bad;
            QCOMPARE(rhythmSettingsFrom(oneBar).swing, 0.5);
        }
    }
    void meterChangeMidPiece() {
        // bars 0-1 in 4/4 (16 slots: global 0-31), bars 2-3 in 3/4 (12 slots: global 32-55)
        auto mc = [](std::initializer_list<int> g) {
            auto c = onsetsAt(g);
            c.timeMap.setMeter(2, 3, 4);
            return c;
        };
        // quarters everywhere: bars 0 and 1 identical, bars 2 and 3 identical, 4/4 vs 3/4 bars never compared -> 1.0 over 2 pairs.
        // onset entropy: 7 equiprobable (meter, slot) keys -> log2 7, normalized by log2 16 (longest bar)
        auto q = computeExtendedMetrics(mc({0, 4, 8, 12, 16, 20, 24, 28, 32, 36, 40, 44, 48, 52}));
        QCOMPARE(raw(q, "rhythm.pattern_similarity"), 1.0);
        QVERIFY(std::abs(raw(q, "rhythm.onset_entropy") - std::log2(7.0)) < 1e-12);
        QVERIFY(std::abs(val(q, "rhythm.onset_entropy") - std::log2(7.0) / 4.0) < 1e-12);
        QCOMPARE(raw(q, "rhythm.lhl_syncopation"), 0.0);
        // onsets 30 34 42 with the meter change: (30 = 4/4 slot 14, level 3) -> 34 passes the bar start 32: +3;
        // (34 = 3/4 slot 2, level 2) -> 42 passes beats 4 and 8 (level 1): +1 -> 4 / 2 = 2.0.
        // all in 4/4 the second pair passes the half bar (level 1 vs 3): +2 -> 2.5
        QVERIFY(std::abs(raw(computeExtendedMetrics(mc({30, 34, 42})), "rhythm.lhl_syncopation") - 2.0) < 1e-12);
        QVERIFY(std::abs(raw(computeExtendedMetrics(onsetsAt({30, 34, 42})), "rhythm.lhl_syncopation") - 2.5) < 1e-12);
    }
    void unknownHandling() {
        for (const char* id : kIds) QVERIFY2(unknown(computeExtendedMetrics(fxEmpty()), id), id);
        auto one = computeExtendedMetrics(fxSingleNote());
        QCOMPARE(raw(one, "rhythm.onset_entropy"), 0.0);
        QCOMPARE(raw(one, "rhythm.duration_entropy"), 0.0);
        QVERIFY(unknown(one, "rhythm.ioi_median"));
        QVERIFY(unknown(one, "rhythm.lhl_syncopation"));
        QVERIFY(unknown(one, "rhythm.pattern_similarity"));
        QVERIFY(unknown(one, "rhythm.metric_accent_alignment"));
        // two onsets: accent alignment needs three
        QVERIFY(unknown(computeExtendedMetrics(onsetsAt({0, 4})), "rhythm.metric_accent_alignment"));
        // equal accents on equally strong positions: zero variance -> unknown
        QVERIFY(unknown(computeExtendedMetrics(onsetsAt({4, 12, 20})), "rhythm.metric_accent_alignment"));
        QVERIFY(get(computeExtendedMetrics(onsetsAt({0, 4})), "rhythm.metric_accent_alignment")->explanation.rfind("unknown:", 0) == 0);
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_rhythm, TestMetricRhythm)
#include "test_metric_rhythm.moc"
