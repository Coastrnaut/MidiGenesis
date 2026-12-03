// MG-262 tonal tension descriptors: known examples on the circle of fifths (worked values in comments),
// planned-vs-measured curve, resolution lag, proxy wording and unknown handling. Written before the
// implementation. Values are a tonal-tension proxy, never perceived tension.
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
bool unknown(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && m->unknown; }
const char* kIds[] = {"tension.pc_dispersion", "tension.centroid_motion", "tension.key_distance", "tension.curve_correlation", "tension.resolution_lag"};

// One Piano track; bar k holds the pitches of bars[k] for the whole bar (4/4, 1920 ticks); empty list = silent bar.
Composition barsOf(std::initializer_list<std::initializer_list<int>> bars, KeySignature key = {0, "major"}) {
    Composition c;
    c.key = key;
    c.timeMap.setTempo(0, 120);
    Track t = fxTrack(c, TrackRole::Piano, 0);
    int b = 0;
    for (auto s : bars) {
        for (int p : s) fxNote(c, t, Tick(b) * 1920, 1920, p);
        ++b;
    }
    c.tracks.push_back(t);
    c.sections = {{"a", "verse", 0, b, 0.5, 0.5, false}};
    return c;
}
}  // namespace

class TestMetricTension : public QObject {
    Q_OBJECT
private slots:
    void registered() {
        for (const char* id : kIds) {
            auto* s = findMetricSpec(id);
            QVERIFY2(s, id);
            QCOMPARE(s->family, std::string("tension"));
            QCOMPARE(int(s->category), int(MetricCategory::Harmony));
            QCOMPARE(int(s->kind), int(MetricKind::Descriptor));
        }
        QCOMPARE(std::count_if(metricRegistry().begin(), metricRegistry().end(), [](const MetricSpec& s) { return s.family == "tension"; }), std::ptrdiff_t(5));
        QVERIFY(metricCount() >= kBaselineMetricCount + 29);
    }
    void knownChordDistances() {
        // C major. Circle-of-fifths angles: C 0 deg, G 30, D 60, ... E 120, B 150, F# 180, F 330.
        // Tonic triad C E G: centroid of 0/120/30 deg = (1.366, 1.366)/3, |c| = 0.643951 -> dispersion 0.356049.
        // G and F triads are the tonic triad rotated by +/-30 deg: distance 2 * 0.643951 * sin(15 deg) = 1/3.
        // F# A# C# (rotated 180 deg): distance 2 * 0.643951 = 1.287901.
        // proxy = (distance / 2 + dispersion) / 2: I 0.178025, IV = V 0.261358, F# 0.5.
        auto c = barsOf({{60, 64, 67}, {67, 71, 74}, {65, 69, 72}, {66, 70, 73}});
        auto w = tonalTensionCurve(c);
        QCOMPARE(w.size(), std::size_t(4));
        for (int i = 0; i < 4; ++i) { QCOMPARE(w[std::size_t(i)].bar, i); QCOMPARE(w[std::size_t(i)].start, Tick(i) * 1920); QCOMPARE(w[std::size_t(i)].soundingTicks, 3.0 * 1920); }
        QVERIFY(std::abs(w[0].keyDistance) < 1e-12);
        QVERIFY(std::abs(w[1].keyDistance - 1.0 / 3) < 1e-9);
        QVERIFY(std::abs(w[2].keyDistance - 1.0 / 3) < 1e-9);
        QVERIFY(std::abs(w[3].keyDistance - 1.287901) < 1e-4);
        for (auto& x : w) QVERIFY(std::abs(x.dispersion - 0.356049) < 1e-4);
        QVERIFY(std::abs(w[0].tension - 0.178025) < 1e-4);
        QVERIFY(std::abs(w[1].tension - 0.261358) < 1e-4);
        QVERIFY(std::abs(w[3].tension - 0.5) < 1e-4);
        auto m = computeExtendedMetrics(c);
        double mean = (w[0].keyDistance + w[1].keyDistance + w[2].keyDistance + w[3].keyDistance) / 4;
        QVERIFY(std::abs(raw(m, "tension.key_distance") - mean) < 1e-12);
        QVERIFY(std::abs(raw(m, "tension.key_distance") - 0.488559) < 1e-4);
        QVERIFY(std::abs(get(m, "tension.key_distance")->value - mean / 2) < 1e-12);
        QVERIFY(std::abs(raw(m, "tension.pc_dispersion") - 0.356049) < 1e-4);
        // minor key: the A minor triad is the tonic triad of A minor -> distance 0
        auto am = tonalTensionCurve(barsOf({{57, 60, 64}}, {9, "minor"}));
        QVERIFY(std::abs(am[0].keyDistance) < 1e-12);
        // custom/unknown scale names use the major tonic triad
        auto cu = tonalTensionCurve(barsOf({{60, 64, 67}}, {0, "no_such_scale"}));
        QVERIFY(std::abs(cu[0].keyDistance) < 1e-12);
    }
    void dispersionVsEntropy() {
        // C+G (adjacent fifths, 30 deg): |c| = cos 15 deg = 0.965926 -> dispersion 0.034074.
        // C+F# (opposite, 180 deg): |c| = 0 -> dispersion 1. Both have duration-weighted pitch-class entropy 1 bit.
        auto a = computeExtendedMetrics(barsOf({{60, 67}})), b = computeExtendedMetrics(barsOf({{60, 66}}));
        QVERIFY(std::abs(raw(a, "pitch.class_entropy_weighted") - 1.0) < 1e-12);
        QVERIFY(std::abs(raw(b, "pitch.class_entropy_weighted") - 1.0) < 1e-12);
        QVERIFY(std::abs(raw(a, "tension.pc_dispersion") - 0.034074) < 1e-4);
        QVERIFY(std::abs(raw(b, "tension.pc_dispersion") - 1.0) < 1e-12);
    }
    void centroidMotion() {
        // C, C, G triads: motions 0 and 1/3 (same rotation argument as above) -> 1/6
        auto m = computeExtendedMetrics(barsOf({{60, 64, 67}, {60, 64, 67}, {67, 71, 74}}));
        QVERIFY(std::abs(raw(m, "tension.centroid_motion") - 1.0 / 6) < 1e-9);
        QVERIFY(std::abs(get(m, "tension.centroid_motion")->value - 1.0 / 12) < 1e-9);
        // a silent bar is skipped: C, (silence), G -> one motion of 1/3
        auto s = barsOf({{60, 64, 67}, {}, {67, 71, 74}});
        QCOMPARE(tonalTensionCurve(s).size(), std::size_t(2));
        QVERIFY(std::abs(raw(computeExtendedMetrics(s), "tension.centroid_motion") - 1.0 / 3) < 1e-9);
    }
    void keyChangesAndMeters() {
        // 3/4: bars are 1440 ticks. C triad in bar 0, G triad in bar 1; key changes to G major at bar 1 -> both distance 0.
        Composition c;
        c.key = {0, "major"};
        c.timeMap.setTempo(0, 120);
        c.timeMap.setMeter(0, 3, 4);
        c.keyChanges = {{1, {7, "major"}}};
        Track t = fxTrack(c, TrackRole::Piano, 0);
        for (int p : {60, 64, 67}) fxNote(c, t, 0, 1440, p);
        for (int p : {67, 71, 74}) fxNote(c, t, 1440, 1440, p);
        c.tracks.push_back(t);
        auto w = tonalTensionCurve(c);
        QCOMPARE(w.size(), std::size_t(2));
        QCOMPARE(w[1].start, Tick(1440));
        QCOMPARE(w[1].end, Tick(2880));
        QVERIFY(std::abs(w[0].keyDistance) < 1e-12);
        QVERIFY(std::abs(w[1].keyDistance) < 1e-12);
        // a note held across two bars contributes to both (single pitch class: dispersion 0)
        auto h = barsOf({});
        Track u = fxTrack(h, TrackRole::Lead, 1);
        fxNote(h, u, 960, 1920, 72);
        h.tracks.push_back(u);
        auto hw = tonalTensionCurve(h);
        QCOMPARE(hw.size(), std::size_t(2));
        QCOMPARE(hw[0].soundingTicks, 960.0);
        QCOMPARE(hw[1].soundingTicks, 960.0);
        QVERIFY(std::abs(hw[0].dispersion) < 1e-12);
    }
    void transpositionInvariance() {
        auto c = fxCMajorSong();
        auto d = c;
        d.key.tonic = 5;
        for (auto& ch : d.chords) { ch.root = theory::pc(ch.root + 5); for (auto& x : ch.pitchClasses) x = theory::pc(x + 5); }
        for (auto& t : d.tracks) for (auto& n : t.notes) n.pitch += 5;
        auto a = computeExtendedMetrics(c), b = computeExtendedMetrics(d);
        for (const char* id : kIds) {
            QCOMPARE(unknown(a, id), unknown(b, id));
            QVERIFY2(std::abs(raw(a, id) - raw(b, id)) < 1e-9, id);
        }
    }
    void cadenceRiseAndFallAllKeys() {
        // I - V7 - I in every major key: the proxy rises on V7 (0.298765) and falls back on I (0.178025)
        for (int k = 0; k < 12; ++k) {
            auto c = barsOf({{60 + k, 64 + k, 67 + k}, {55 + k, 59 + k, 62 + k, 65 + k}, {60 + k, 64 + k, 67 + k}}, {k, "major"});
            auto w = tonalTensionCurve(c);
            QCOMPARE(w.size(), std::size_t(3));
            QVERIFY2(w[1].tension > w[0].tension && w[1].tension > w[2].tension, std::to_string(k).c_str());
            QVERIFY(std::abs(w[1].tension - 0.298765) < 1e-4);
        }
    }
    void curveCorrelation() {
        // three one-bar sections: I (0.178), V7 (0.299), F# major (0.5), planned 0.2 / 0.5 / 0.8 -> strongly positive
        auto c = barsOf({{60, 64, 67}, {55, 59, 62, 65}, {66, 70, 73}});
        c.sections = {{"a", "verse", 0, 1, 0.5, 0.2, false}, {"b", "build", 1, 1, 0.5, 0.5, false}, {"c", "climax", 2, 1, 0.5, 0.8, false}};
        auto m = computeExtendedMetrics(c);
        QVERIFY(raw(m, "tension.curve_correlation") > 0.9);
        QVERIFY(std::abs(get(m, "tension.curve_correlation")->value - (raw(m, "tension.curve_correlation") + 1) / 2) < 1e-12);
        QVERIFY(std::abs(get(m, "tension.curve_correlation")->confidence - 0.5) < 1e-12);
        std::swap(c.sections[0].tension, c.sections[2].tension);
        auto r = computeExtendedMetrics(c);
        QVERIFY(get(r, "tension.curve_correlation")->raw < -0.9);
        QVERIFY(!get(r, "tension.curve_correlation")->unknown);
    }
    void resolutionLag() {
        // section A (bars 0-3): C | cluster C-C#-D-D# | cluster | C -> proxy 0.178 0.558 0.558 0.178;
        //   peak bar 1 (first maximum), threshold = midpoint(0.558, 0.178); bar 2 above, bar 3 below -> lag 2
        // section B (bars 4-7): C C C F# -> peak at bar 7, never resolves inside -> censored lag 8 - 7 = 1
        // mean (2 + 1) / 2 = 1.5 bars, normalized 1.5 / 8
        auto c = barsOf({{60, 64, 67}, {60, 61, 62, 63}, {60, 61, 62, 63}, {60, 64, 67}, {60, 64, 67}, {60, 64, 67}, {60, 64, 67}, {66, 70, 73}});
        c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}, {"b", "chorus", 4, 4, 0.5, 0.5, false}};
        auto m = computeExtendedMetrics(c);
        QVERIFY(std::abs(raw(m, "tension.resolution_lag") - 1.5) < 1e-12);
        QVERIFY(std::abs(get(m, "tension.resolution_lag")->value - 1.5 / 8) < 1e-12);
        QVERIFY(get(m, "tension.resolution_lag")->explanation.find("1 unresolved") != std::string::npos);
        // a flat section has no peak -> unknown
        QVERIFY(unknown(computeExtendedMetrics(barsOf({{60, 64, 67}, {60, 64, 67}, {60, 64, 67}})), "tension.resolution_lag"));
    }
    void proxyWordingAndNoPerceptionClaim() {
        for (const char* id : kIds) {
            auto* s = findMetricSpec(id);
            std::string text = s->formula + " " + s->direction;
            QVERIFY2(s->direction.find("tonal tension proxy") != std::string::npos, id);
            for (const char* banned : {"perceived", "emotion", "better", "pleasant"}) QVERIFY2(text.find(banned) == std::string::npos, id);
        }
        // the two curve-based metrics name the proxy explicitly
        QVERIFY(findMetricSpec("tension.curve_correlation")->formula.find("tonal tension proxy") != std::string::npos);
        QVERIFY(findMetricSpec("tension.resolution_lag")->formula.find("tonal tension proxy") != std::string::npos);
    }
    void unknownHandling() {
        for (const char* id : kIds) {
            QVERIFY2(unknown(computeExtendedMetrics(fxEmpty()), id), id);
            QVERIFY2(unknown(computeExtendedMetrics(fxDrumsOnly()), id), id);
        }
        QVERIFY(tonalTensionCurve(fxEmpty()).empty());
        // a single bar: dispersion and distance known; motion, lag and correlation unknown
        auto one = computeExtendedMetrics(barsOf({{60, 64, 67}}));
        QVERIFY(!unknown(one, "tension.pc_dispersion"));
        QVERIFY(!unknown(one, "tension.key_distance"));
        QVERIFY(unknown(one, "tension.centroid_motion"));
        QVERIFY(unknown(one, "tension.resolution_lag"));
        QVERIFY(unknown(one, "tension.curve_correlation"));
        // three sections but a flat plan -> correlation unknown
        auto f = barsOf({{60, 64, 67}, {55, 59, 62, 65}, {66, 70, 73}});
        f.sections = {{"a", "verse", 0, 1, 0.5, 0.5, false}, {"b", "verse", 1, 1, 0.5, 0.5, false}, {"c", "verse", 2, 1, 0.5, 0.5, false}};
        QVERIFY(unknown(computeExtendedMetrics(f), "tension.curve_correlation"));
        QVERIFY(get(computeExtendedMetrics(f), "tension.curve_correlation")->explanation.rfind("unknown:", 0) == 0);
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_tension, TestMetricTension)
#include "test_metric_tension.moc"
