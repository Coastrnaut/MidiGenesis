// MG-264 cross-track groove descriptors: synthetic multitrack fixtures (worked values in comments),
// genre-conditioned interpretation and unknown handling. Written before the implementation.
// 4/4, PPQ 480 (one sixteenth = 120 ticks), tolerance = ppq / 8 = 60 ticks.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <set>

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
const char* kIds[] = {"groove.kick_bass_alignment", "groove.complementary_coverage", "groove.accent_agreement", "groove.onset_collision_density",
                      "groove.timing_deviation"};
const char* kGenres[] = {"house", "funk", "rock", "hiphop"};

Composition base(double bpm = 120) {
    Composition c;
    c.key = {0, "major"};
    c.timeMap.setTempo(0, bpm);
    return c;
}
// A part with notes at the given ticks (pitch, velocity per note optional).
Track part(Composition& c, TrackRole role, int channel, std::initializer_list<Tick> ticks, int pitch, std::initializer_list<int> vel = {}) {
    Track t = fxTrack(c, role, channel);
    auto v = vel.begin();
    for (Tick k : ticks) {
        fxNote(c, t, k, 100, pitch, v != vel.end() ? *v : 90);
        if (v != vel.end()) ++v;
    }
    return t;
}
}  // namespace

class TestMetricGroove : public QObject {
    Q_OBJECT
private slots:
    void registered() {
        for (const char* id : kIds) {
            auto* s = findMetricSpec(id);
            QVERIFY2(s, id);
            QCOMPARE(s->family, std::string("groove"));
            QCOMPARE(int(s->category), int(MetricCategory::Rhythm));
            QCOMPARE(int(s->kind), int(MetricKind::Descriptor));
        }
        QCOMPARE(std::count_if(metricRegistry().begin(), metricRegistry().end(), [](const MetricSpec& s) { return s.family == "groove"; }), std::ptrdiff_t(5));
        QVERIFY(metricCount() >= kBaselineMetricCount + 40);
    }
    void kickBassAlignment() {
        // kick (36) on the four beats, hi-hat (42) on every eighth (not a kick); bass at 0, 720, 960, 1500.
        // kicks matched within 60 ticks: 0, 960, 1440 (1500 is 60 away) -> 3 of 4; bass matched: 0, 960, 1500 -> 3 of 4
        // -> (3 + 3) / 8 = 0.75
        auto c = base();
        Track d = part(c, TrackRole::Drums, 9, {0, 480, 960, 1440}, 36);
        for (int i = 0; i < 8; ++i) fxNote(c, d, i * 240, 60, 42, 70);
        c.tracks.push_back(d);
        c.tracks.push_back(part(c, TrackRole::Bass, 1, {0, 720, 960, 1500}, 36));
        auto m = computeExtendedMetrics(c);
        QCOMPARE(raw(m, "groove.kick_bass_alignment"), 0.75);
        QVERIFY(std::abs(get(m, "groove.kick_bass_alignment")->confidence - 8.0 / 64) < 1e-15);
        // a kick on MIDI channel 10 in a track of another role counts too (GM 35 = acoustic bass drum); 61 ticks is outside
        auto e = base();
        e.tracks.push_back(part(e, TrackRole::Other, 9, {0, 480}, 35));
        e.tracks.push_back(part(e, TrackRole::Bass, 1, {0, 541}, 40));
        QCOMPARE(raw(computeExtendedMetrics(e), "groove.kick_bass_alignment"), 0.5);
    }
    void coverageAndCollisions() {
        // one bar, sixteenth slots: drums {0,4,8,12}, bass {0,6,10}, lead {2,3,14}
        // union {0,2,3,4,6,8,10,12,14} = 9; busiest part 4; universe 16 -> coverage (9 - 4) / (16 - 4) = 5/12
        // collisions: only slot 0 holds two parts -> 1/9
        auto c = base();
        c.tracks.push_back(part(c, TrackRole::Drums, 9, {0, 480, 960, 1440}, 42));
        c.tracks.push_back(part(c, TrackRole::Bass, 1, {0, 720, 1200}, 36));
        c.tracks.push_back(part(c, TrackRole::Lead, 0, {240, 360, 1680}, 72));
        auto m = computeAllMetrics(c);
        QVERIFY(std::abs(raw(m, "groove.complementary_coverage") - 5.0 / 12) < 1e-12);
        QVERIFY(std::abs(raw(m, "groove.onset_collision_density") - 1.0 / 9) < 1e-12);
        // pitch-based register collisions are a different notion (bass 36 and lead 72 never close)
        QVERIFY(get(m, "arrangement.register_collisions") != nullptr);
    }
    void accentAgreement() {
        // per-slot velocities on the four beats: drums 120 60 100 60, bass 110 50 90 50 (same deviations) -> r = 1
        auto c = base();
        c.tracks.push_back(part(c, TrackRole::Drums, 9, {0, 480, 960, 1440}, 42, {120, 60, 100, 60}));
        c.tracks.push_back(part(c, TrackRole::Bass, 1, {0, 480, 960, 1440}, 36, {110, 50, 90, 50}));
        auto two = computeExtendedMetrics(c);
        QVERIFY(std::abs(raw(two, "groove.accent_agreement") - 1.0) < 1e-12);
        QVERIFY(std::abs(get(two, "groove.accent_agreement")->value - 1.0) < 1e-12);
        // a lead with the inverse profile 60 120 60 120: r = -3000 / sqrt(2700 * 3600) = -0.9622504 against both
        // -> mean (1 - 2 * 0.9622504) / 3
        c.tracks.push_back(part(c, TrackRole::Lead, 0, {0, 480, 960, 1440}, 72, {60, 120, 60, 120}));
        const double r = -3000.0 / std::sqrt(2700.0 * 3600.0);
        QVERIFY(std::abs(r + 0.9622504) < 1e-6);
        auto three = computeExtendedMetrics(c);
        QVERIFY(std::abs(raw(three, "groove.accent_agreement") - (1.0 + 2 * r) / 3) < 1e-12);
        QVERIFY(std::abs(get(three, "groove.accent_agreement")->confidence - 3.0 / 6) < 1e-15);
    }
    void timingDeviationMilliseconds() {
        // bass 10 ticks behind the kick on every beat: 10 ticks at 120 BPM = 10 * 500 / 480 ms = 10.41667 ms,
        // at 60 BPM 20.83333 ms (physical time). Alignment stays 1.0 (tempo invariant).
        for (double bpm : {120.0, 60.0}) {
            auto c = base(bpm);
            c.tracks.push_back(part(c, TrackRole::Drums, 9, {0, 480, 960, 1440}, 36));
            c.tracks.push_back(part(c, TrackRole::Bass, 1, {10, 490, 970, 1450}, 36));
            auto m = computeExtendedMetrics(c);
            const double expect = 10.0 * (60000.0 / bpm) / 480.0;
            QVERIFY(std::abs(raw(m, "groove.timing_deviation") - expect) < 1e-9);
            QVERIFY(std::abs(get(m, "groove.timing_deviation")->value - std::min(1.0, expect / 30.0)) < 1e-12);
            QCOMPARE(raw(m, "groove.kick_bass_alignment"), 1.0);
        }
        QVERIFY(std::abs(10.0 * 500.0 / 480.0 - 10.4167) < 1e-4);
        // perfectly quantized parts: 0 ms
        auto q = base();
        q.tracks.push_back(part(q, TrackRole::Drums, 9, {0, 480}, 36));
        q.tracks.push_back(part(q, TrackRole::Bass, 1, {0, 480}, 36));
        QCOMPARE(raw(computeExtendedMetrics(q), "groove.timing_deviation"), 0.0);
    }
    void genreConditionedTargets() {
        for (const char* id : kIds) {
            for (const char* g : kGenres) QVERIFY2(findStyleTarget(g, id).has_value(), id);
            // some normalized value is inside one genre's range and outside another's
            bool differs = false;
            for (int k = 0; k <= 100 && !differs; ++k) {
                MetricValue v{id, 0.0, "", k / 100.0, 1.0, false, ""};
                std::set<int> fits;
                for (const char* g : kGenres) fits.insert(int(interpretMetric(v, g)));
                differs = fits.size() > 1;
            }
            QVERIFY2(differs, id);
        }
        for (const auto& t : styleTargets())
            if (t.metricId.rfind("groove.", 0) == 0) QVERIFY(t.rationale.find("uncalibrated") != std::string::npos);
        // 9 ms (normalized 0.3): above the house range, within the hip-hop range
        MetricValue ms{"groove.timing_deviation", 9.0, "milliseconds", 0.3, 1.0, false, ""};
        QCOMPARE(int(interpretMetric(ms, "house")), int(TargetFit::Above));
        QCOMPARE(int(interpretMetric(ms, "hiphop")), int(TargetFit::Within));
        auto names = styleNames();
        for (const char* g : kGenres) QVERIFY(std::find(names.begin(), names.end(), g) != names.end());
    }
    void declaredSwingOnGrid() {
        // drums at 0 and 320 (2:1 swung off-beat), bass at 0 and 290 (slightly ahead of the swung off-beat).
        // undeclared: 320 / 120 = 2.67 -> slot 3, 290 / 120 = 2.42 -> slot 2: union {0, 2, 3}, collisions {0} -> 1/3.
        // swing 2/3 declared: 320 -> 240 (slot 2), 290 -> 290 * 240 / 320 = 217.5 (1.81 -> slot 2): union {0, 2}, both collide -> 1.0.
        // (A straight off-beat under declared swing maps to exactly 1.5 sixteenths, a rounding boundary, so it is not used here.)
        auto c = base();
        c.tracks.push_back(part(c, TrackRole::Drums, 9, {0, 320}, 42));
        c.tracks.push_back(part(c, TrackRole::Bass, 1, {0, 290}, 36));
        QVERIFY(std::abs(raw(computeExtendedMetrics(c), "groove.onset_collision_density") - 1.0 / 3) < 1e-12);
        QCOMPARE(raw(computeGrooveDescriptors(c, RhythmSettings{2.0 / 3.0}), "groove.onset_collision_density"), 1.0);
        c.metadata["analysis.swing"] = "0.6667";
        QCOMPARE(raw(computeExtendedMetrics(c), "groove.onset_collision_density"), 1.0);
    }
    void unknownHandling() {
        for (const char* id : kIds) QVERIFY2(unknown(computeExtendedMetrics(fxEmpty()), id), id);
        // a single part
        auto one = base();
        one.tracks.push_back(part(one, TrackRole::Lead, 0, {0, 480, 960}, 72));
        for (const char* id : kIds) QVERIFY2(unknown(computeExtendedMetrics(one), id), id);
        // drums without a bass drum note, plus bass: no kick -> unknown
        auto nk = base();
        nk.tracks.push_back(part(nk, TrackRole::Drums, 9, {0, 480}, 42));
        nk.tracks.push_back(part(nk, TrackRole::Bass, 1, {0, 480}, 36));
        QVERIFY(unknown(computeExtendedMetrics(nk), "groove.kick_bass_alignment"));
        // kick but no bass track -> unknown
        auto nb = base();
        nb.tracks.push_back(part(nb, TrackRole::Drums, 9, {0, 480}, 36));
        nb.tracks.push_back(part(nb, TrackRole::Lead, 0, {0, 480}, 72));
        QVERIFY(unknown(computeExtendedMetrics(nb), "groove.kick_bass_alignment"));
        // the busiest part fills every slot of the bar: nothing left to complement
        auto full = base();
        Track h = fxTrack(full, TrackRole::Drums, 9);
        for (int i = 0; i < 16; ++i) fxNote(full, h, i * 120, 60, 42);
        full.tracks.push_back(h);
        full.tracks.push_back(part(full, TrackRole::Bass, 1, {0}, 36));
        auto f = computeExtendedMetrics(full);
        QVERIFY(unknown(f, "groove.complementary_coverage"));
        QVERIFY(std::abs(raw(f, "groove.onset_collision_density") - 1.0 / 16) < 1e-12);
        QVERIFY(get(f, "groove.complementary_coverage")->explanation.rfind("unknown:", 0) == 0);
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_groove, TestMetricGroove)
#include "test_metric_groove.moc"
