// MG-258 pitch statistics: analytic fixtures (arithmetic shown), transposition invariance and unknown handling.
// Written before the implementation.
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
double raw(const std::vector<MetricValue>& v, const char* id) {
    auto* m = get(v, id);
    return m && !m->unknown ? m->raw : -1.0;
}
bool unknown(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && m->unknown; }
const char* kPitchIds[] = {"pitch.range_semitones", "pitch.class_entropy_weighted", "pitch.class_transition_entropy", "pitch.unique_count", "pitch.repeated_ratio",
                           "pitch.register_shift_jsd"};

// Lead line C4 E4 G4 C4 C4 E4 (MIDI 60 64 67 60 60 64), quarters (480) except the last note (960).
Composition analyticLine() {
    auto c = fxBase(2);
    c.sections = {{"a", "verse", 0, 2, 0.5, 0.5, false}};
    Track t = fxTrack(c, TrackRole::Lead, 0);
    const int p[] = {60, 64, 67, 60, 60, 64};
    for (int i = 0; i < 6; ++i) fxNote(c, t, i * 480, i == 5 ? 960 : 480, p[i]);
    c.tracks.push_back(t);
    return c;
}
Composition transposed(Composition c, int semis) {
    for (auto& t : c.tracks) if (t.role != TrackRole::Drums) for (auto& n : t.notes) n.pitch += semis;
    return c;
}
}  // namespace

class TestMetricPitch : public QObject {
    Q_OBJECT
private slots:
    void registeredAndDocumented() {
        for (const char* id : kPitchIds) {
            auto* s = findMetricSpec(id);
            QVERIFY2(s, id);
            QVERIFY(!s->baseline);
            QCOMPARE(s->family, std::string("pitch"));
            QVERIFY(!s->units.empty() && s->units != "ratio 0..1 (normalized; raw = value)");
        }
        // family-relative: later families append to the registry
        QCOMPARE(std::count_if(metricRegistry().begin(), metricRegistry().end(), [](const MetricSpec& s) { return s.family == "pitch"; }), std::ptrdiff_t(6));
        QVERIFY(metricCount() >= kBaselineMetricCount + 6);
        QCOMPARE(computeAllMetrics(fxCMajorSong()).size(), metricCount());
    }
    void analyticLineFixture() {
        auto m = computeExtendedMetrics(analyticLine());
        // range: 67 - 60 = 7 semitones; normalized 7/60
        QCOMPARE(raw(m, "pitch.range_semitones"), 7.0);
        QVERIFY(std::abs(get(m, "pitch.range_semitones")->value - 7.0 / 60.0) < 1e-15);
        // duration-weighted pc histogram: C = 480*3 = 1440, E = 480 + 960 = 1440, G = 480; total 3360
        // p = (3/7, 3/7, 1/7); H = -(2 * 3/7 log2 3/7 + 1/7 log2 1/7) = 1.0477650 + 0.4010507 = 1.4488157 bits
        double h = -(2 * (3.0 / 7) * std::log2(3.0 / 7) + (1.0 / 7) * std::log2(1.0 / 7));
        QVERIFY(std::abs(h - 1.4488157) < 1e-6);
        QVERIFY(std::abs(raw(m, "pitch.class_entropy_weighted") - h) < 1e-12);
        QVERIFY(std::abs(get(m, "pitch.class_entropy_weighted")->value - h / std::log2(12.0)) < 1e-12);
        // transitions (pc): 0->4, 4->7, 7->0, 0->0, 0->4. Given 0: next 4 (2/3) or 0 (1/3), H = 0.9182958 bits, weight 3/5;
        // given 4 or 7 the next class is certain. H(next|prev) = 3/5 * 0.9182958 = 0.5509775 bits
        double hc = 0.6 * -((2.0 / 3) * std::log2(2.0 / 3) + (1.0 / 3) * std::log2(1.0 / 3));
        QVERIFY(std::abs(hc - 0.5509775) < 1e-6);
        QVERIFY(std::abs(raw(m, "pitch.class_transition_entropy") - hc) < 1e-12);
        // distinct pitches {60, 64, 67} = 3; normalized 3/48
        QCOMPARE(raw(m, "pitch.unique_count"), 3.0);
        // repeated: one of five transitions (60 -> 60) = 0.2
        QVERIFY(std::abs(raw(m, "pitch.repeated_ratio") - 0.2) < 1e-15);
        // a single section -> register shift unknown, not zero
        QVERIFY(unknown(m, "pitch.register_shift_jsd"));
        // confidence grows with material: 6 notes / 64, 5 transitions / 64
        QVERIFY(std::abs(get(m, "pitch.range_semitones")->confidence - 6.0 / 64) < 1e-15);
        QVERIFY(std::abs(get(m, "pitch.repeated_ratio")->confidence - 5.0 / 64) < 1e-15);
    }
    void registerShiftJsd() {
        // Section a: one whole note in octave band 5 (C4). Section b: half note band 5 (C4) + half note band 6 (C5).
        // P = (1, 0), Q = (1/2, 1/2), M = (3/4, 1/4)
        // KL(P||M) = log2(4/3) = 0.4150375; KL(Q||M) = 1/2 log2(2/3) + 1/2 log2(2) = -0.2924813 + 0.5 = 0.2075187
        // JSD = (0.4150375 + 0.2075187) / 2 = 0.3112781 bits
        auto c = fxBase(2);
        c.sections = {{"a", "verse", 0, 1, 0.5, 0.5, false}, {"b", "chorus", 1, 1, 0.5, 0.5, false}};
        Track t = fxTrack(c, TrackRole::Piano, 0);
        fxNote(c, t, 0, 1920, 60);
        fxNote(c, t, 1920, 960, 60);
        fxNote(c, t, 2880, 960, 72);
        c.tracks.push_back(t);
        double expect = 0.5 * (std::log2(4.0 / 3) + (0.5 * std::log2(2.0 / 3) + 0.5));
        QVERIFY(std::abs(expect - 0.3112781) < 1e-6);
        auto m = computeExtendedMetrics(c);
        QVERIFY(std::abs(raw(m, "pitch.register_shift_jsd") - expect) < 1e-12);
        // disjoint registers -> 1 bit; identical registers -> 0
        auto d = c; d.tracks[0].notes[1].pitch = 84; d.tracks[0].notes[2].pitch = 85;
        QVERIFY(std::abs(raw(computeExtendedMetrics(d), "pitch.register_shift_jsd") - 1.0) < 1e-12);
        auto s = c; s.tracks[0].notes[2].pitch = 64;
        QVERIFY(std::abs(raw(computeExtendedMetrics(s), "pitch.register_shift_jsd")) < 1e-12);
        // whole-composition register distance API
        auto r = registerHistogramDistance(c, d);
        QVERIFY(r && *r > 0.0 && *r <= 1.0);
        QVERIFY(std::abs(*registerHistogramDistance(c, c)) < 1e-12);
        QVERIFY(!registerHistogramDistance(c, fxDrumsOnly()));
    }
    void transpositionInvariance() {
        for (auto [name, c] : {std::pair<const char*, Composition>{"c_major_song", fxCMajorSong()}, {"syncopated", fxSyncopatedExpressive()}, {"line", analyticLine()}}) {
            auto m0 = computeExtendedMetrics(c);
            for (int semis : {5, -7, 12}) {
                auto m1 = computeExtendedMetrics(transposed(c, semis));
                for (const char* id : {"pitch.range_semitones", "pitch.class_entropy_weighted", "pitch.class_transition_entropy", "pitch.unique_count", "pitch.repeated_ratio"})
                    QVERIFY2(std::abs(raw(m0, id) - raw(m1, id)) < 1e-12, (std::string(name) + " " + id).c_str());
            }
            // octave transposition shifts every octave band equally: register JSD unchanged
            QVERIFY(std::abs(raw(m0, "pitch.register_shift_jsd") - raw(computeExtendedMetrics(transposed(c, 12)), "pitch.register_shift_jsd")) < 1e-12);
        }
    }
    void unknownHandling() {
        for (const Composition& c : {fxEmpty(), fxDrumsOnly()}) {
            auto m = computeExtendedMetrics(c);
            for (const char* id : kPitchIds) {
                QVERIFY2(unknown(m, id), id);
                QCOMPARE(get(m, id)->value, 0.0);
                QCOMPARE(get(m, id)->confidence, 0.0);
                QVERIFY(get(m, id)->explanation.rfind("unknown:", 0) == 0);
            }
        }
        auto one = computeExtendedMetrics(fxSingleNote());
        QCOMPARE(raw(one, "pitch.range_semitones"), 0.0);  // a single note spans 0 semitones (known, low confidence)
        QCOMPARE(raw(one, "pitch.unique_count"), 1.0);
        QCOMPARE(raw(one, "pitch.class_entropy_weighted"), 0.0);
        QVERIFY(unknown(one, "pitch.class_transition_entropy"));
        QVERIFY(unknown(one, "pitch.repeated_ratio"));
        QVERIFY(unknown(one, "pitch.register_shift_jsd"));
    }
    void distinctFromBaseline() {
        // Pitch statistics read the whole texture; the baseline melody metrics read one skyline line.
        // A low bass under a narrow lead widens pitch.range_semitones but leaves melody.range_usage unchanged.
        auto c = fxBase(4);
        Track lead = fxTrack(c, TrackRole::Lead, 0), bass = fxTrack(c, TrackRole::Bass, 1);
        for (int i = 0; i < 16; ++i) fxNote(c, lead, i * 480, 400, 72 + (i % 3));
        c.tracks.push_back(lead);
        auto withBass = c;
        for (int i = 0; i < 4; ++i) fxNote(withBass, bass, i * 1920, 1800, 36);
        withBass.tracks.push_back(bass);
        auto a = computeAllMetrics(c), b = computeAllMetrics(withBass);
        QCOMPARE(raw(a, "melody.range_usage"), raw(b, "melody.range_usage"));
        QCOMPARE(raw(a, "pitch.range_semitones"), 2.0);   // 74 - 72
        QCOMPARE(raw(b, "pitch.range_semitones"), 38.0);  // 74 - 36
        // weighted entropy differs from the count-based melody pitch entropy when durations differ
        QVERIFY(raw(b, "pitch.class_entropy_weighted") != raw(b, "melody.pitch_entropy") * std::log2(12.0));
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_pitch, TestMetricPitch)
#include "test_metric_pitch.moc"
