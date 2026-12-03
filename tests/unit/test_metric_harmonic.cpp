// MG-260 harmonic descriptors: synthetic harmony comparisons (arithmetic shown), intentional-dissonance
// settings (declared tensions), non-redundancy against the baseline harmony metrics and unknown handling.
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
double raw(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && !m->unknown ? m->raw : -1.0; }
double val(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && !m->unknown ? m->value : -1.0; }
bool unknown(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && m->unknown; }
const char* kIds[] = {"harmony.chord_tone_duration", "harmony.accented_nct_resolution", "harmony.change_rate", "harmony.common_tone_retention",
                      "harmony.progression_entropy", "harmony.cadence_coverage"};
// C major, one chord per bar (1920 ticks) from the given roman numerals.
Composition withProgression(std::initializer_list<const char*> romans) {
    Composition c;
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    int b = 0;
    for (const char* r : romans) {
        auto ch = theory::romanToChord(r, c.key).value();
        c.chords.push_back({c.timeMap.barToTick(b), 1920, ch.symbol(), r, ch.root, ch.pitchClasses(), -1, false});
        ++b;
    }
    c.sections = {{"a", "verse", 0, b, 0.5, 0.5, false}};
    return c;
}
}  // namespace

class TestMetricHarmonic : public QObject {
    Q_OBJECT
private slots:
    void registered() {
        for (const char* id : kIds) {
            auto* s = findMetricSpec(id);
            QVERIFY2(s, id);
            QCOMPARE(s->family, std::string("harmony.ext"));
            QCOMPARE(int(s->category), int(MetricCategory::Harmony));
        }
        QCOMPARE(std::count_if(metricRegistry().begin(), metricRegistry().end(), [](const MetricSpec& s) { return s.family == "harmony.ext"; }), std::ptrdiff_t(6));
        QVERIFY(metricCount() >= kBaselineMetricCount + 18);
    }
    void chordToneDurationAndIntentionalTensions() {
        // One bar of C (C E G). Lead: C5 on the downbeat for 480 ticks (chord tone), D5 from tick 720 for 1200 ticks (off-beat, non-chord tone).
        // Baseline harmony.chord_tone_ratio sees only the on-beat C5 -> 1/1 = 1.0.
        // chord_tone_duration = 480 / (480 + 1200) = 2/7.
        auto c = withProgression({"I"});
        Track t = fxTrack(c, TrackRole::Lead, 0);
        fxNote(c, t, 0, 480, 72);
        fxNote(c, t, 720, 1200, 74);
        c.tracks.push_back(t);
        auto all = computeAllMetrics(c);
        QCOMPARE(val(all, "harmony.chord_tone_ratio"), 1.0);
        QVERIFY(std::abs(raw(all, "harmony.chord_tone_duration") - 2.0 / 7) < 1e-12);
        // Intentional dissonance: declaring the 9th (2 semitones above the root) as a planned tension makes D a chord tone -> 1680/1680.
        auto withNinth = computeHarmonicDescriptors(c, HarmonicSettings{{2}});
        QVERIFY(std::abs(raw(withNinth, "harmony.chord_tone_duration") - 1.0) < 1e-12);
        QVERIFY(get(withNinth, "harmony.chord_tone_duration")->explanation.find("tensions") != std::string::npos);
        // The same setting via composition metadata (malformed entries ignored, out-of-range dropped)
        c.metadata["analysis.tensions"] = "x, 2 ,99";
        QCOMPARE(harmonicSettingsFrom(c).tensions, std::vector<int>{2});
        QVERIFY(std::abs(raw(computeExtendedMetrics(c), "harmony.chord_tone_duration") - 1.0) < 1e-12);
        // the frozen baseline is unaffected by the setting
        QCOMPARE(val(computeAllMetrics(c), "harmony.chord_tone_ratio"), 1.0);
    }
    void accentedNonChordToneResolution() {
        // Bars: C (C E G), F (F A C). Lead quarters on every beat:
        // t0 D5  NCT over C -> next C5 (step 2, chord tone)   resolved
        // t480 C5 chord tone
        // t960 F5 NCT over C -> next E5 (step 1, chord tone)  resolved
        // t1440 E5 chord tone
        // t1920 B4 NCT over F -> next E5 (leap 5)             unresolved
        // t2400 E5 NCT over F -> next F5 (step 1, chord tone) resolved
        // t2880 F5 chord tone
        // t3360 G5 NCT over F, last note                      excluded (no following note)
        // -> 3 resolved of 4 = 0.75
        auto c = withProgression({"I", "IV"});
        Track t = fxTrack(c, TrackRole::Lead, 0);
        const int p[] = {74, 72, 77, 76, 71, 76, 77, 79};
        for (int i = 0; i < 8; ++i) fxNote(c, t, i * 480, 440, p[i]);
        c.tracks.push_back(t);
        auto m = computeExtendedMetrics(c);
        QVERIFY(std::abs(raw(m, "harmony.accented_nct_resolution") - 0.75) < 1e-12);
        QVERIFY(std::abs(get(m, "harmony.accented_nct_resolution")->confidence - 4.0 / 16) < 1e-15);
        // all chord tones on the beats -> no accented non-chord tone -> unknown (not 1.0, not 0)
        auto ct = withProgression({"I"});
        Track u = fxTrack(ct, TrackRole::Lead, 0);
        for (int i = 0; i < 4; ++i) fxNote(ct, u, i * 480, 440, i % 2 ? 76 : 72);
        ct.tracks.push_back(u);
        QVERIFY(unknown(computeExtendedMetrics(ct), "harmony.accented_nct_resolution"));
    }
    void progressionDescriptors() {
        // I IV V I I IV V I: consecutive I chords (bars 3, 4) merge -> 7 chords, 6 changes over 8 bars = 0.75 changes/bar
        auto c = withProgression({"I", "IV", "V", "I", "I", "IV", "V", "I"});
        auto m = computeExtendedMetrics(c);
        QVERIFY(std::abs(raw(m, "harmony.change_rate") - 0.75) < 1e-12);
        QVERIFY(std::abs(val(m, "harmony.change_rate") - 0.75 / 4) < 1e-12);
        // common tones: I{0,4,7}->IV{0,5,9} 1/3, IV->V{2,7,11} 0, V->I 1/3, repeated twice -> (4/3)/6 = 2/9
        QVERIFY(std::abs(raw(m, "harmony.common_tone_retention") - 2.0 / 9) < 1e-12);
        // root motions: C->F 5, F->G 2, G->C 5 (x2) -> {5: 4, 2: 2}; H = -(2/3 log2 2/3 + 1/3 log2 1/3) = 0.9182958 bits
        double h = -((2.0 / 3) * std::log2(2.0 / 3) + (1.0 / 3) * std::log2(1.0 / 3));
        QVERIFY(std::abs(h - 0.9182958) < 1e-6);
        QVERIFY(std::abs(raw(m, "harmony.progression_entropy") - h) < 1e-12);
        // phrase ends at bars 4 and 8: V -> I both times (authentic) -> 2/2
        QCOMPARE(raw(m, "harmony.cadence_coverage"), 1.0);
        // static harmony: same rhythm regularity as above (baseline 1.0 for both) but 0 changes per bar
        auto st = withProgression({"I", "I", "I", "I"});
        auto ms = computeAllMetrics(st), mc = computeAllMetrics(c);
        QCOMPARE(val(ms, "harmony.harmonic_rhythm_regularity"), val(mc, "harmony.harmonic_rhythm_regularity"));
        QCOMPARE(raw(ms, "harmony.change_rate"), 0.0);
        QVERIFY(unknown(ms, "harmony.common_tone_retention"));  // a single (merged) chord
        QVERIFY(unknown(ms, "harmony.progression_entropy"));
        QVERIFY(unknown(ms, "harmony.cadence_coverage"));
    }
    void cadenceTypesBeyondTonicEndings() {
        // I IV I V x2: every phrase ends on V (half cadence). Baseline cadence_strength (section ends on tonic) = 0;
        // cadence coverage counts the half cadences -> 2/2.
        auto h = computeAllMetrics(withProgression({"I", "IV", "I", "V", "I", "IV", "I", "V"}));
        QCOMPARE(val(h, "harmony.cadence_strength"), 0.0);
        QCOMPARE(raw(h, "harmony.cadence_coverage"), 1.0);
        // deceptive V -> vi at both phrase ends
        QCOMPARE(raw(computeExtendedMetrics(withProgression({"I", "IV", "V", "vi", "I", "IV", "V", "vi"})), "harmony.cadence_coverage"), 1.0);
        // plagal IV -> I
        QCOMPARE(raw(computeExtendedMetrics(withProgression({"I", "V", "IV", "I", "I", "V", "IV", "I"})), "harmony.cadence_coverage"), 1.0);
        // non-cadential IV -> vi endings
        QCOMPARE(raw(computeExtendedMetrics(withProgression({"I", "iii", "IV", "vi", "I", "iii", "IV", "vi"})), "harmony.cadence_coverage"), 0.0);
    }
    void transpositionInvariance() {
        // same progression in D major: all six values identical
        auto c = withProgression({"I", "IV", "V", "I", "ii", "V", "vi", "I"});
        Track t = fxTrack(c, TrackRole::Lead, 0);
        const int p[] = {74, 72, 77, 76, 71, 76, 77, 79, 72, 74, 76, 77, 79, 77, 76, 74};
        for (int i = 0; i < 16; ++i) fxNote(c, t, i * 960, 900, p[i]);
        c.tracks.push_back(t);
        auto d = c;
        d.key.tonic = 2;
        for (auto& ch : d.chords) { ch.root = theory::pc(ch.root + 2); for (auto& x : ch.pitchClasses) x = theory::pc(x + 2); }
        for (auto& n : d.tracks[0].notes) n.pitch += 2;
        auto a = computeExtendedMetrics(c), b = computeExtendedMetrics(d);
        for (const char* id : kIds) QVERIFY2(std::abs(raw(a, id) - raw(b, id)) < 1e-12, id);
    }
    void unknownHandling() {
        for (const char* id : kIds) QVERIFY2(unknown(computeExtendedMetrics(fxEmpty()), id), id);
        // notes but no chord map: every chord-dependent descriptor is unknown
        auto nc = fxCMajorSong();
        nc.chords.clear();
        for (const char* id : kIds) QVERIFY2(unknown(computeExtendedMetrics(nc), id), id);
        // drums only over a chord map: note-based descriptors unknown, chord-map descriptors known
        auto d = computeExtendedMetrics(fxDrumsOnly());
        QVERIFY(unknown(d, "harmony.chord_tone_duration"));
        QVERIFY(unknown(d, "harmony.accented_nct_resolution"));
        QVERIFY(std::abs(raw(d, "harmony.change_rate") - 0.75) < 1e-12);  // I IV V I over 4 bars: 3 changes / 4 bars
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_harmonic, TestMetricHarmonic)
#include "test_metric_harmonic.moc"
