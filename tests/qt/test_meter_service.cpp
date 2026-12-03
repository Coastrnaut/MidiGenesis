// MG-517 meter service over the shared transport. Logical playback only: no audio device is opened, so every reading
// here is labelled logical (device output is never measured or claimed).
#include "mg_test_main.h"
#include <QtTest>
#include <cmath>

#include "midigenesis/qt/meters.h"

using namespace mg;
using namespace mg::qt;
using namespace mg::exporter;
using mg::transport::TransportOwner;

namespace {
Composition song() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    for (int k = 0; k < 2; ++k) {
        Track t;
        t.id = c.allocateId();
        t.channel = k;
        t.program = k * 40;
        for (int i = 0; i < 8; ++i) t.notes.push_back({c.allocateId(), Tick(i) * 480, 400, 60 + k * 7 + (i % 3), k ? 40 : 110});
        c.tracks.push_back(t);
    }
    return c;
}
}  // namespace

class TestMeterService : public QObject {
    Q_OBJECT
private slots:
    void logicalModeIsLabelled() {  // FR-007, SC-004
        TransportService s(false);
        MeterService m(&s);
        QCOMPARE(m.mode(), MeterMode::Logical);
        QVERIFY(m.modeLabel().contains("logical playhead"));
        QVERIFY(m.modeLabel().contains("not from device output"));
        const auto r = m.reading();
        QVERIFY(!r.valid);
        QCOMPARE(r.invalidReason, std::string("No song audio loaded"));
        QCOMPARE(r.mode, MeterMode::Logical);
    }

    void refusesWithoutSongAudio() {
        TransportService s;
        MeterService m(&s);
        const Composition c = song();
        QCOMPARE(m.measure(c, {}).error().code, std::string("meters.not_song"));
        QVERIFY(s.claimAndLoad(TransportOwner::InstrumentPreview, "preview", "p", c).ok());
        QCOMPARE(m.measure(c, {}).error().code, std::string("meters.not_song"));
        QCOMPARE(m.measureCount(), 0);
    }

    void masterIsThePlayedPcm() {  // FR-002
        TransportService s;
        MeterService m(&s);
        const Composition c = song();
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
        QVERIFY(m.measure(c, {}).ok());
        QVERIFY(m.measured());
        const PcmSource* src = s.player()->source();
        const auto expect = measurePcm16(reinterpret_cast<const std::int16_t*>(src->pcm().constData()), std::size_t(src->frames()), 2,
                                         m.timeline()->windowFrames);
        QCOMPARE(m.masterWindows().size(), expect.size());
        for (std::size_t i = 0; i < expect.size(); ++i) QCOMPARE(m.masterWindows()[i].peakDbfs, expect[i].peakDbfs);
        // The played mix is the limited 16-bit audio: its first window is sounding and below full scale.
        QVERIFY(!m.masterWindows().front().silent());
    }

    void levelsOnlyWhilePlaying() {  // US1 scenario 3 (analysis C1): a note starts at 0, yet stopped reads silent
        TransportService s;
        MeterService m(&s);
        const Composition c = song();
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
        QVERIFY(m.measure(c, {}).ok());
        auto r = m.reading();
        QVERIFY(r.valid);
        QVERIFY(!r.master.sounding);
        for (const auto& t : r.tracks) QVERIFY(!t.level.sounding);
        QVERIFY(s.play().ok());
        s.seek(0.1);
        r = m.reading();
        QVERIFY(r.master.sounding);
        const auto* loud = r.find(c.tracks[0].id);
        const auto* quiet = r.find(c.tracks[1].id);
        QVERIFY(loud->level.sounding && quiet->level.sounding);
        QVERIFY(loud->level.peakDbfs > quiet->level.peakDbfs);
        s.pause();
        r = m.reading();
        QVERIFY(!r.find(c.tracks[0].id)->level.sounding);
    }

    void invalidAfterInvalidationReleaseAndPreemption() {  // FR-008
        TransportService s;
        MeterService m(&s);
        const Composition c = song();
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
        QVERIFY(m.measure(c, {}).ok());
        s.invalidate(TransportOwner::Song);  // an edit made the song audio stale
        QVERIFY(!m.measured());
        QVERIFY(!m.reading().valid);
        QCOMPARE(m.measure(c, {}).error().code, std::string("meters.stale"));
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());  // re-rendered under the same key
        QVERIFY(!m.measured());  // the earlier measurement belongs to the earlier render
        QVERIFY(m.measure(c, {}).ok());
        QVERIFY(m.measured());

        TransportService t;
        MeterService n(&t);
        QVERIFY(t.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
        QVERIFY(n.measure(c, {}).ok());
        QVERIFY(t.claimAndLoad(TransportOwner::InstrumentPreview, "preview", "track:1", c).ok());  // preempts the song
        QVERIFY(!n.measured());
        QCOMPARE(n.reading().invalidReason, std::string("No song audio loaded"));
        QVERIFY(n.timeline() == nullptr);  // cleared on owner change

        TransportService u;
        MeterService o(&u);
        QVERIFY(u.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
        QVERIFY(o.measure(c, {}).ok());
        u.release(TransportOwner::Song);
        QVERIFY(!o.reading().valid);

        // New song audio under another key (a preview mix change) invalidates the old measurement.
        TransportService v;
        MeterService q(&v);
        QVERIFY(v.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
        QVERIFY(q.measure(c, {}).ok());
        Composition c2 = c;
        c2.tracks[1].muted = true;
        QVERIFY(v.claimAndLoad(TransportOwner::Song, "song", "song|mix2", c2).ok());
        QVERIFY(!q.measured());
    }

    void measuringNeverChangesTheSong() {  // FR-010
        TransportService s;
        MeterService m(&s);
        const Composition c = song();
        const Composition before = c;
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
        QVERIFY(m.measure(c, {}).ok());
        QVERIFY(c.tracks == before.tracks);
    }
};

MG_QTEST_GUILESS_MAIN(test_meter_service, TestMeterService)
#include "test_meter_service.moc"
