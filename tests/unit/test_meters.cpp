// MG-517 per-track meters (core): every level is a measurement of rendered samples. The oracle below recomputes peak
// and RMS directly from an independent render of each stem; inactive tracks have no windows; clipping latches.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>

#include "midigenesis/export/audio.h"
#include "midigenesis/export/meters.h"
#include "midigenesis/export/mixer.h"

using namespace mg;
using namespace mg::exporter;

namespace {
// Track 0: loud (velocity 120) notes in beats 0-1, rest in beats 2-3, a note in beat 4. Track 1: quiet (velocity 30)
// notes throughout. 120 bpm: one beat = 0.5 s.
Composition twoTracks() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track a;
    a.id = c.allocateId();
    a.name = "Loud";
    a.program = 0;
    a.notes.push_back({c.allocateId(), 0, 900, 60, 120});
    a.notes.push_back({c.allocateId(), 1920, 400, 64, 120});
    c.tracks.push_back(a);
    Track b;
    b.id = c.allocateId();
    b.name = "Quiet";
    b.channel = 1;
    b.program = 48;
    for (int i = 0; i < 5; ++i) b.notes.push_back({c.allocateId(), Tick(i) * 480, 440, 55, 30});
    c.tracks.push_back(b);
    return c;
}

struct Oracle { double peak; double rms; bool clipped; };
Oracle oracle(const audio::Buffer& b, std::size_t window, std::size_t wf) {
    double peak = 0, sum = 0;
    bool clipped = false;
    const std::size_t f0 = window * wf, f1 = std::min(b.frames(), f0 + wf);
    for (std::size_t f = f0; f < f1; ++f)
        for (int ch = 0; ch < b.channels; ++ch) {
            const double x = std::fabs(double(b.samples[f * 2 + std::size_t(ch)]));
            peak = std::max(peak, x);
            sum += x * x;
            clipped = clipped || x >= 0.999;
        }
    const double n = double((f1 - f0) * std::size_t(b.channels));
    auto db = [](double v) { return v > 0 ? std::max(-120.0, 20 * std::log10(v)) : -120.0; };
    return {db(peak), db(std::sqrt(sum / n)), clipped};
}
}  // namespace

class TestMeters : public QObject {
    Q_OBJECT
private slots:
    void windowsMatchDirectComputation() {  // FR-003
        audio::Buffer b;
        b.sampleRate = 1000;
        b.samples.assign(2 * 250, 0.0f);
        for (std::size_t f = 0; f < 100; ++f) { b.samples[f * 2] = 0.5f; b.samples[f * 2 + 1] = -0.25f; }
        b.samples[2 * 120] = 1.0f;  // full scale in window 2
        auto w = measureWindows(b, 50);
        QCOMPARE(w.size(), std::size_t(5));
        QVERIFY(std::fabs(w[0].peakDbfs - 20 * std::log10(0.5)) < 1e-4);
        QVERIFY(std::fabs(w[0].rmsDbfs - 20 * std::log10(std::sqrt((0.25 + 0.0625) / 2))) < 1e-4);
        QVERIFY(!w[0].clipped);
        QVERIFY(w[2].clipped);
        QVERIFY(w[3].silent());
        QCOMPARE(double(w[3].peakDbfs), kMeterFloorDbfs);
        QVERIFY(w[3].rmsDbfs <= float(kMeterFloorDbfs));
    }

    void pcm16Measurement() {
        std::vector<std::int16_t> pcm(2 * 100, 0);
        for (std::size_t i = 0; i < 100; ++i) pcm[i] = 16384;
        auto w = measurePcm16(pcm.data(), 100, 2, 50);
        QCOMPARE(w.size(), std::size_t(2));
        QVERIFY(std::fabs(w[0].peakDbfs - 20 * std::log10(16384.0 / 32767.0)) < 1e-4);
        QVERIFY(w[1].silent());  // 100 interleaved samples = frames 0..49 only
        QVERIFY(measurePcm16(nullptr, 10, 2, 5).empty());
    }

    void stemsEqualIndependentOracle() {  // FR-001, FR-005, SC-001
        const Composition c = twoTracks();
        audio::RenderOptions opt;
        auto tl = measureTrackMeters(c, {}, opt, nullptr);
        QVERIFY(tl.ok());
        QCOMPARE(tl.value().source, std::string("observed_render"));
        QCOMPARE(tl.value().instrument, std::string(audio::kInstrumentSetId));
        const std::size_t wf = std::size_t(tl.value().windowFrames);
        QCOMPARE(wf, std::size_t(2205));
        for (const Track& t : c.tracks) {
            // Independent stem: the original track list with every other track muted (stereo position unchanged).
            Composition stem = c;
            for (auto& o : stem.tracks) o.muted = o.id != t.id;
            audio::RenderOptions so = opt;
            so.limiter = false;
            auto buf = audio::render(stem, so);
            QVERIFY(buf.ok());
            const TrackMeter* m = tl.value().find(t.id);
            QVERIFY(m && m->state == MeterState::Active);
            QCOMPARE(m->windows.size(), (buf.value().frames() + wf - 1) / wf);
            for (std::size_t w = 0; w < m->windows.size(); ++w) {
                const Oracle o = oracle(buf.value(), w, wf);
                QVERIFY2(std::fabs(m->windows[w].peakDbfs - o.peak) < 0.01, qPrintable(QString("peak window %1").arg(w)));
                QVERIFY2(std::fabs(m->windows[w].rmsDbfs - o.rms) < 0.01, qPrintable(QString("rms window %1").arg(w)));
                QCOMPARE(m->windows[w].clipped, o.clipped);
            }
        }
        // Louder track reads higher in a shared passage (0.1 s); the loud track is silent in its rest (1.25 s).
        MeterFollower f;
        auto r = f.read(tl.value(), {}, 0.1, MeterMode::Logical);
        const TrackLevel* loud = r.find(c.tracks[0].id);
        const TrackLevel* quiet = r.find(c.tracks[1].id);
        QVERIFY(loud->level.sounding && quiet->level.sounding);
        QVERIFY(loud->level.peakDbfs > quiet->level.peakDbfs + 6.0f);
        r = f.read(tl.value(), {}, 1.6, MeterMode::Logical);
        QVERIFY(!r.find(c.tracks[0].id)->level.sounding);  // rest: silent, not a decaying fake level
        QCOMPARE(meterText(*r.find(c.tracks[0].id)), std::string("silent"));
        QVERIFY(r.find(c.tracks[1].id)->level.sounding);
    }

    void inactiveTracksHaveNoWindows() {  // FR-004, SC-002
        Composition c = twoTracks();
        Track empty;
        empty.id = c.allocateId();
        c.tracks.push_back(empty);
        // Muted
        c.tracks[0].muted = true;
        auto tl = measureTrackMeters(c, {}, {}, nullptr);
        QVERIFY(tl.ok());
        auto* m0 = tl.value().find(c.tracks[0].id);
        QCOMPARE(m0->state, MeterState::Inactive);
        QCOMPARE(m0->reason, Audibility::Muted);
        QVERIFY(m0->windows.empty());
        QCOMPARE(tl.value().find(empty.id)->reason, Audibility::Empty);
        QVERIFY(tl.value().find(empty.id)->windows.empty());
        // Soloed elsewhere and preview muted
        c.tracks[0].muted = false;
        c.tracks[0].solo = true;
        tl = measureTrackMeters(c, {}, {}, nullptr);
        QCOMPARE(tl.value().find(c.tracks[1].id)->reason, Audibility::SoloedElsewhere);
        QVERIFY(tl.value().find(c.tracks[1].id)->windows.empty());
        c.tracks[0].solo = false;
        PreviewMix mix;
        mix.strips[c.tracks[1].id].previewMute = true;
        tl = measureTrackMeters(c, mix, {}, nullptr);
        QCOMPARE(tl.value().find(c.tracks[1].id)->reason, Audibility::PreviewMuted);
        QVERIFY(tl.value().find(c.tracks[0].id)->state == MeterState::Active);
        MeterFollower f;
        auto r = f.read(tl.value(), {}, 0.1, MeterMode::Logical);
        QCOMPARE(meterText(*r.find(c.tracks[1].id)), std::string("Inactive: preview muted"));
        QCOMPARE(meterText(*r.find(empty.id)), std::string("Inactive: no notes"));
        QVERIFY(!r.find(c.tracks[1].id)->level.sounding);
        c.tracks[0].muted = true;
        mix.strips.clear();
        tl = measureTrackMeters(c, mix, {}, nullptr);
        r = f.read(tl.value(), {}, 0.1, MeterMode::Logical);
        QCOMPARE(meterText(*r.find(c.tracks[0].id)), std::string("Inactive: muted"));
        c.tracks[0].muted = false;
        c.tracks[1].solo = true;
        tl = measureTrackMeters(c, mix, {}, nullptr);
        r = f.read(tl.value(), {}, 0.1, MeterMode::Logical);
        QCOMPARE(meterText(*r.find(c.tracks[0].id)), std::string("Inactive: soloed elsewhere"));
    }

    void stemFailureIsReportedNotEstimated() {
        Composition c = twoTracks();
        audio::RenderOptions opt;
        opt.maxSeconds = 1.0;  // the stems are longer: the render refuses
        auto tl = measureTrackMeters(c, {}, opt, nullptr);
        QVERIFY(tl.ok());
        for (const auto& m : tl.value().tracks) {
            QCOMPARE(m.state, MeterState::NotMeasured);
            QCOMPARE(m.error, std::string("audio.too_long"));
            QVERIFY(m.windows.empty());
        }
        MeterFollower f;
        auto r = f.read(tl.value(), {}, 0.1, MeterMode::Logical);
        QCOMPARE(meterText(r.tracks[0]), std::string("Not measured: audio.too_long"));
        QVERIFY(!measureTrackMeters(c, {}, {}, nullptr, 0.0).ok());
        QCOMPARE(measureTrackMeters(c, {}, {}, nullptr, -1.0).error().code, std::string("meters.bad_window"));
    }

    void clipLatchesAndResets() {  // FR-006, SC-003
        Composition c;
        c.timeMap.setTempo(0, 120);
        Track t;
        t.id = c.allocateId();
        // A dense loud chord starting at 1.0 s drives the unlimited stem past full scale.
        for (int p = 0; p < 12; ++p) t.notes.push_back({c.allocateId(), 960, 480, 48 + p, 127});
        c.tracks.push_back(t);
        audio::RenderOptions opt;
        opt.masterGain = 1.0;
        auto tl = measureTrackMeters(c, {}, opt, nullptr);
        QVERIFY(tl.ok());
        QVERIFY(tl.value().tracks[0].clippedSamples > 0);
        MeterFollower f;
        auto r = f.read(tl.value(), {}, 0.2, MeterMode::Logical);
        QVERIFY(!r.tracks[0].level.clipLatched);  // before the clipping passage
        r = f.read(tl.value(), {}, 1.9, MeterMode::Logical);  // passed the clipping windows (jump forward)
        QVERIFY(r.tracks[0].level.clipLatched);
        QVERIFY(meterText(r.tracks[0]).find(" CLIP") != std::string::npos);
        r = f.read(tl.value(), {}, 2.5, MeterMode::Logical);
        QVERIFY(r.tracks[0].level.clipLatched);  // latched
        f.resetClips();
        r = f.read(tl.value(), {}, 2.6, MeterMode::Logical);
        QVERIFY(!r.tracks[0].level.clipLatched);
        // Backward seek reads only the new window: from 2.6 back to 0.1 latches nothing.
        r = f.read(tl.value(), {}, 0.1, MeterMode::Logical);
        QVERIFY(!r.tracks[0].level.clipLatched);
        // A quiet fixture never latches.
        auto quiet = measureTrackMeters(twoTracks(), {}, {}, nullptr);
        MeterFollower g;
        for (double s = 0; s < 3.0; s += 0.1) {
            auto q = g.read(quiet.value(), {}, s, MeterMode::Logical);
            for (const auto& l : q.tracks) QVERIFY(!l.level.clipLatched);
        }
    }

    void masterWindowsFollowAndLatch() {
        std::vector<MeterWindow> master(10);
        master[3].peakDbfs = -1.0f;
        master[3].rmsDbfs = -3.0f;
        master[5].clipped = true;
        master[5].peakDbfs = 0.0f;
        MeterTimeline tl;
        tl.sampleRate = 1000;
        tl.windowFrames = 100;  // 0.1 s windows
        MeterFollower f;
        auto r = f.read(tl, master, 0.35, MeterMode::Device);
        QVERIFY(r.valid && r.master.sounding);
        QCOMPARE(r.master.peakDbfs, -1.0f);
        QCOMPARE(r.mode, MeterMode::Device);
        r = f.read(tl, master, 0.75, MeterMode::Device);
        QVERIFY(r.master.clipLatched);
        QCOMPARE(meterText(r.master), std::string("silent CLIP"));
    }

    void logicalModeIsLabelled() {  // FR-007, SC-004
        const std::string logical = meterModeLabel(MeterMode::Logical);
        QVERIFY(logical.find("logical playhead") != std::string::npos);
        QVERIFY(logical.find("not from device output") != std::string::npos);
        QVERIFY(logical.find("not loudness") != std::string::npos);
        QCOMPARE(std::string(meterModeName(MeterMode::Logical)), std::string("logical"));
        QVERIFY(std::string(meterModeLabel(MeterMode::Device)).find("logical") == std::string::npos);
    }

    void memoryIsBounded() {  // SC-005, NFR-001: 10 minutes, 16 tracks, 50 ms windows
        MeterTimeline tl;
        const std::size_t windows = std::size_t(600.0 / 0.05);
        for (int i = 0; i < 16; ++i) {
            TrackMeter m;
            m.state = MeterState::Active;
            m.windows.resize(windows);
            m.windows.shrink_to_fit();
            tl.tracks.push_back(std::move(m));
        }
        QVERIFY2(tl.bytes() < 4u * 1024 * 1024, qPrintable(QString::number(tl.bytes())));
    }
};

MG_QTEST_GUILESS_MAIN(test_meters, TestMeters)
#include "test_meters.moc"
