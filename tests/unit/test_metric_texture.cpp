// MG-265 texture descriptors: empty, monophonic and polyphonic fixtures (worked values in comments),
// neutral-descriptor and style checks, non-redundancy with the baseline. Written before the implementation.
// 4/4, PPQ 480 (beat = 480 ticks, bar = 1920 ticks).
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
bool near(double a, double b, double eps = 1e-12) { return std::abs(a - b) < eps; }
const char* kIds[] = {"texture.polyphony_mean", "texture.polyphony_variance", "texture.empty_beat_rate", "texture.sustained_overlap",
                      "texture.register_occupancy", "texture.active_track_variance", "texture.density_arc"};
const char* kStyled[] = {"texture.polyphony_mean", "texture.empty_beat_rate", "texture.sustained_overlap", "texture.active_track_variance"};
const char* kStyles[] = {"common_practice", "pop_rock", "electronic"};

Composition base() {
    Composition c;
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    return c;
}
// Lead C4..C5 in quarter notes (two bars).
Composition mono() {
    auto c = base();
    Track t = fxTrack(c, TrackRole::Lead, 0);
    const int p[] = {60, 62, 64, 65, 67, 69, 71, 72};
    for (int i = 0; i < 8; ++i) fxNote(c, t, i * 480, 480, p[i]);
    c.tracks.push_back(t);
    return c;
}
// Pad C3-E3-G3 held through bar 0; lead 72 74 76 77 in quarters over it; bar 1 silent; lead 72 on beat 1 of bar 2.
Composition poly() {
    auto c = base();
    Track pad = fxTrack(c, TrackRole::Pad, 1), lead = fxTrack(c, TrackRole::Lead, 0);
    for (int p : {48, 52, 55}) fxNote(c, pad, 0, 1920, p);
    const int m[] = {72, 74, 76, 77};
    for (int i = 0; i < 4; ++i) fxNote(c, lead, i * 480, 480, m[i]);
    fxNote(c, lead, 3840, 480, 72);
    c.tracks.push_back(pad);
    c.tracks.push_back(lead);
    return c;
}
// Bars with n evenly spaced notes each (legato), one section per bar.
Composition densityBars(std::initializer_list<int> perBar) {
    auto c = base();
    Track t = fxTrack(c, TrackRole::Lead, 0);
    int b = 0;
    for (int n : perBar) {
        for (int k = 0; k < n; ++k) fxNote(c, t, b * 1920 + k * (1920 / n), 1920 / n, 60 + k);
        c.sections.push_back({"s" + std::to_string(b), "verse", b, 1, 0.5, 0.5, false});
        ++b;
    }
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestMetricTexture : public QObject {
    Q_OBJECT
private slots:
    void registered() {
        for (const char* id : kIds) {
            auto* s = findMetricSpec(id);
            QVERIFY2(s, id);
            QCOMPARE(s->family, std::string("texture"));
            QCOMPARE(int(s->category), int(MetricCategory::Arrangement));
        }
        QCOMPARE(std::count_if(metricRegistry().begin(), metricRegistry().end(), [](const MetricSpec& s) { return s.family == "texture"; }), std::ptrdiff_t(7));
        QVERIFY(metricCount() >= kBaselineMetricCount + 47);
        // the family is appended after groove and computeTextureDescriptors matches computeExtendedMetrics
        auto all = computeExtendedMetrics(poly());
        auto tex = computeTextureDescriptors(poly());
        QCOMPARE(tex.size(), std::size_t(7));
        for (std::size_t i = 0; i < tex.size(); ++i) {
            QCOMPARE(tex[i].id, std::string(kIds[i]));
            QCOMPARE(get(all, kIds[i])->raw, tex[i].raw);
        }
    }
    void emptyFixture() {
        for (const char* id : kIds) {
            QVERIFY2(unknown(computeExtendedMetrics(fxEmpty()), id), id);
            QVERIFY(get(computeExtendedMetrics(fxEmpty()), id)->explanation.rfind("unknown:", 0) == 0);
        }
        QVERIFY(textureDensityCurve(fxEmpty()).empty());
        // drums only: no pitched note -> pitch-based descriptors unknown; time-based ones known
        auto d = computeExtendedMetrics(fxDrumsOnly());
        for (const char* id : {"texture.polyphony_mean", "texture.polyphony_variance", "texture.sustained_overlap", "texture.register_occupancy"})
            QVERIFY2(unknown(d, id), id);
        QCOMPARE(raw(d, "texture.empty_beat_rate"), 0.0);         // every beat has a drum hit sounding
        QCOMPARE(raw(d, "texture.active_track_variance"), 0.0);
        QVERIFY(unknown(d, "texture.density_arc"));               // four equal bars: no density variation
        // a single note: one onset time, one beat, one bar
        auto s = computeExtendedMetrics(fxSingleNote());
        QCOMPARE(raw(s, "texture.polyphony_mean"), 1.0);
        QVERIFY(unknown(s, "texture.sustained_overlap"));
        QVERIFY(unknown(s, "texture.active_track_variance"));
        QVERIFY(unknown(s, "texture.density_arc"));
        // zero-duration notes never sound
        auto z = base();
        Track t = fxTrack(z, TrackRole::Lead, 0);
        fxNote(z, t, 0, 0, 60);
        z.tracks.push_back(t);
        for (const char* id : kIds) QVERIFY2(unknown(computeExtendedMetrics(z), id), id);
    }
    void monophonicFixture() {
        auto m = computeExtendedMetrics(mono());
        QCOMPARE(raw(m, "texture.polyphony_mean"), 1.0);
        QCOMPARE(get(m, "texture.polyphony_mean")->value, 0.0);  // (1 - 1) / 7
        QCOMPARE(raw(m, "texture.polyphony_variance"), 0.0);
        QCOMPARE(raw(m, "texture.register_occupancy"), 1.0);     // C5 is a new band but never sounds with C4..B4
        QCOMPARE(raw(m, "texture.sustained_overlap"), 0.0);
        QCOMPARE(raw(m, "texture.empty_beat_rate"), 0.0);
        QCOMPARE(raw(m, "texture.active_track_variance"), 0.0);
        QVERIFY(unknown(m, "texture.density_arc"));              // two bars only
        QVERIFY(near(get(m, "texture.polyphony_mean")->confidence, 8.0 / 64));
    }
    void polyphonicFixture() {
        // segments: [0,1920) pad 48 52 55 + lead -> 4 pitches in bands 4 and 6; [3840,4320) one pitch, band 6
        // mean (4 x 1920 + 1 x 480) / 2400 = 3.4; variance (1920 x 0.36 + 480 x 5.76) / 2400 = 1.44
        // register (2 x 1920 + 1 x 480) / 2400 = 1.8; sustained: onset times 0 480 960 1440 3840, the middle three over the pad -> 3/5
        auto m = computeExtendedMetrics(poly());
        QVERIFY(near(raw(m, "texture.polyphony_mean"), 3.4));
        QVERIFY(near(get(m, "texture.polyphony_mean")->value, 2.4 / 7));
        QVERIFY(near(raw(m, "texture.polyphony_variance"), 1.44));
        QVERIFY(near(get(m, "texture.polyphony_variance")->value, 0.36));
        QVERIFY(near(raw(m, "texture.register_occupancy"), 1.8));
        QVERIFY(near(get(m, "texture.register_occupancy")->value, 0.2));
        QVERIFY(near(raw(m, "texture.sustained_overlap"), 0.6));
        // doubling a lead pitch in another track does not add a sounding pitch
        auto d = poly();
        Track dbl = fxTrack(d, TrackRole::Strings, 2);
        fxNote(d, dbl, 0, 480, 72);
        d.tracks.push_back(dbl);
        QVERIFY(near(raw(computeExtendedMetrics(d), "texture.polyphony_mean"), 3.4));
    }
    void blockChordsVsPad() {
        // triads attacked together twice: thick (3 pitches) but nothing enters over a held note
        auto c = base();
        Track p = fxTrack(c, TrackRole::Piano, 0);
        for (int b = 0; b < 2; ++b)
            for (int x : {60, 64, 67}) fxNote(c, p, b * 1920, 1920, x);
        c.tracks.push_back(p);
        auto m = computeExtendedMetrics(c);
        QCOMPARE(raw(m, "texture.polyphony_mean"), 3.0);
        QCOMPARE(raw(m, "texture.polyphony_variance"), 0.0);
        QCOMPARE(raw(m, "texture.sustained_overlap"), 0.0);
        QVERIFY(raw(computeExtendedMetrics(poly()), "texture.sustained_overlap") > 0.5);
    }
    void silenceAndLayering() {
        // beats end at 4320: 9 beats; beats 4..7 silent -> 4/9; tracks per beat 2 2 2 2 0 0 0 0 1: mean 1, variance 8/9
        auto m = computeExtendedMetrics(poly());
        QVERIFY(near(raw(m, "texture.empty_beat_rate"), 4.0 / 9));
        QVERIFY(near(raw(m, "texture.active_track_variance"), 8.0 / 9));
        QVERIFY(near(get(m, "texture.active_track_variance")->value, 2.0 / 9));
        QVERIFY(near(get(m, "texture.empty_beat_rate")->confidence, 9.0 / 64));
        // a note sounding across a beat boundary fills both beats; beats follow a 3/4 meter
        auto w = base();
        w.timeMap.setMeter(0, 3, 4);
        Track t = fxTrack(w, TrackRole::Lead, 0);
        fxNote(w, t, 240, 480, 60);   // covers beats 0 and 1
        fxNote(w, t, 1440, 480, 62);  // bar 1 beat 0 (bar = 1440 ticks); beat 2 of bar 0 silent
        w.tracks.push_back(t);
        QVERIFY(near(raw(computeExtendedMetrics(w), "texture.empty_beat_rate"), 1.0 / 4));
    }
    void densityArcAndCurve() {
        // densities per quarter note 7/4, 0, 1/4 against sin(pi (i + 0.5) / 3) -> r = -0.6099942813304187
        auto curve = textureDensityCurve(poly());
        QCOMPARE(curve.size(), std::size_t(3));
        QVERIFY(near(curve[0], 1.75) && near(curve[1], 0.0) && near(curve[2], 0.25));
        auto m = computeExtendedMetrics(poly());
        QVERIFY(near(raw(m, "texture.density_arc"), -0.6099942813304187, 1e-9));
        QVERIFY(near(get(m, "texture.density_arc")->value, (1 - 0.6099942813304187) / 2, 1e-9));
        // arch 1 2 4 2 1 vs the same bars in valley order 4 2 1 1 2
        QVERIFY(near(raw(computeExtendedMetrics(densityBars({1, 2, 4, 2, 1})), "texture.density_arc"), 0.8859053438189312, 1e-9));
        QVERIFY(near(raw(computeExtendedMetrics(densityBars({4, 2, 1, 1, 2})), "texture.density_arc"), -0.7634762363846711, 1e-9));
    }
    void neutralDescriptorsAndStyles() {
        for (const char* id : kIds) {
            auto* s = findMetricSpec(id);
            QCOMPARE(int(s->kind), int(MetricKind::Descriptor));
            QVERIFY2(s->direction.find("better") == std::string::npos && s->direction.find("quality") == std::string::npos, id);
        }
        int rows = 0;
        for (const auto& t : styleTargets())
            if (t.metricId.rfind("texture.", 0) == 0) {
                ++rows;
                QVERIFY(t.rationale.find("uncalibrated") != std::string::npos);
            }
        QCOMPARE(rows, 12);
        for (const char* id : kStyled) {
            for (const char* st : kStyles) QVERIFY2(findStyleTarget(st, id).has_value(), id);
            bool differs = false;
            for (int k = 0; k <= 100 && !differs; ++k) {
                MetricValue v{id, 0.0, "", k / 100.0, 1.0, false, ""};
                std::set<int> fits;
                for (const char* st : kStyles) fits.insert(int(interpretMetric(v, st)));
                differs = fits.size() > 1;
            }
            QVERIFY2(differs, id);
        }
        // values never depend on the declared style
        auto c = poly();
        auto plain = computeTextureDescriptors(c);
        c.metadata["analysis.style"] = "electronic";
        auto styled = computeTextureDescriptors(c);
        for (std::size_t i = 0; i < plain.size(); ++i) QCOMPARE(styled[i].raw, plain[i].raw);
    }
    void edgeCasesPitchAndMeter() {
        // a pitch outside MIDI 0..127 is ignored by the pitch-based descriptors (still part of the timeline)
        auto c = base();
        Track t = fxTrack(c, TrackRole::Lead, 0);
        fxNote(c, t, 0, 480, 60);
        fxNote(c, t, 0, 480, 130);
        c.tracks.push_back(t);
        QCOMPARE(raw(computeExtendedMetrics(c), "texture.polyphony_mean"), 1.0);
        // 3/4: density per quarter note of a 3-quarter bar
        auto w = base();
        w.timeMap.setMeter(0, 3, 4);
        Track l = fxTrack(w, TrackRole::Lead, 0);
        for (Tick s : {0, 480, 960, 1440, 2880, 3360}) fxNote(w, l, s, 240, 60);
        w.tracks.push_back(l);
        auto curve = textureDensityCurve(w);
        QCOMPARE(curve.size(), std::size_t(3));
        QVERIFY(near(curve[0], 1.0) && near(curve[1], 1.0 / 3) && near(curve[2], 2.0 / 3));
    }
    void longInputBeatCap() {
        // one note lasting 70,000 beats: only the first 65,536 beats are walked; bounded time
        auto c = base();
        Track t = fxTrack(c, TrackRole::Pad, 0);
        fxNote(c, t, 0, Tick(70000) * 480, 60);
        c.tracks.push_back(t);
        QElapsedTimer timer;
        timer.start();
        auto m = computeTextureDescriptors(c);
        QVERIFY(timer.elapsed() < 1000);
        QCOMPARE(raw(m, "texture.empty_beat_rate"), 0.0);
        QCOMPARE(get(m, "texture.empty_beat_rate")->confidence, 1.0);
        QVERIFY(get(m, "texture.empty_beat_rate")->explanation.find("65536 beats") != std::string::npos);
    }
    void distinctFromBaseline() {
        // off-beat staccato: beat-sampled baseline polyphony sees nothing, polyphony mean sees one pitch
        auto o = base();
        Track t = fxTrack(o, TrackRole::Lead, 0);
        for (int i = 0; i < 8; ++i) fxNote(o, t, 240 + i * 480, 120, 60 + i);
        o.tracks.push_back(t);
        auto om = computeAllMetrics(o);
        QVERIFY(!unknown(om, "arrangement.polyphony"));
        QCOMPARE(get(om, "arrangement.polyphony")->value, 0.0);
        QCOMPARE(raw(om, "texture.polyphony_mean"), 1.0);
        // three-octave monophonic sweep: wide range, a single band at a time
        auto s = base();
        Track sw = fxTrack(s, TrackRole::Lead, 0);
        for (int i = 0; i < 4; ++i) fxNote(s, sw, i * 480, 480, 60 + 12 * i);
        s.tracks.push_back(sw);
        auto sm = computeAllMetrics(s);
        QCOMPARE(raw(sm, "pitch.range_semitones"), 36.0);
        QCOMPARE(raw(sm, "texture.register_occupancy"), 1.0);
        // equal note counts (16 each): bass throughout vs bass entering at bar 2 in eighths
        auto layer = [](bool late) {
            auto c = base();
            Track lead = fxTrack(c, TrackRole::Lead, 0), bass = fxTrack(c, TrackRole::Bass, 1);
            for (int i = 0; i < 16; ++i) fxNote(c, lead, i * 480, 480, 72);
            for (int i = 0; i < 16; ++i) {
                if (late) fxNote(c, bass, 3840 + i * 240, 240, 36);
                else fxNote(c, bass, i * 480, 480, 36);
            }
            c.tracks.push_back(lead);
            c.tracks.push_back(bass);
            return computeAllMetrics(c);
        };
        auto thr = layer(false), lat = layer(true);
        QCOMPARE(get(thr, "arrangement.density_balance")->value, get(lat, "arrangement.density_balance")->value);
        QCOMPARE(raw(thr, "texture.active_track_variance"), 0.0);
        QVERIFY(near(raw(lat, "texture.active_track_variance"), 0.25));  // beats 1 x 8, 2 x 8
        // same bar densities in arch and valley order: section contrast identical, arc opposite sign
        auto a = computeAllMetrics(densityBars({1, 2, 4, 2, 1})), r = computeAllMetrics(densityBars({4, 2, 1, 1, 2}));
        QVERIFY(near(get(a, "arrangement.section_contrast")->value, get(r, "arrangement.section_contrast")->value));
        QVERIFY(raw(a, "texture.density_arc") > 0 && get(r, "texture.density_arc")->raw < 0);
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_texture, TestMetricTexture)
#include "test_metric_texture.moc"
