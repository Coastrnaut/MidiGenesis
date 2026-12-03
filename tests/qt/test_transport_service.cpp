// MG-512 transport service: the single player behind every owner (logical playback; no audio device is opened).
#include "mg_test_main.h"
#include <QSignalSpy>
#include <QtTest>
#include <algorithm>

#include "midigenesis/qt/transport.h"

using namespace mg;
using namespace mg::qt;
using mg::transport::PlayState;
using mg::transport::TransportOwner;

namespace {
Composition phrase(int notes, int pitch = 60) {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track t; t.id = c.allocateId(); t.role = TrackRole::Piano;
    for (int i = 0; i < notes; ++i) t.notes.push_back({c.allocateId(), Tick(i) * 480, 400, pitch + (i % 5), 90});
    c.tracks.push_back(t);
    return c;
}
bool nextReadSilent(TransportService& s) {
    QByteArray buf(8192, '\x7f');
    s.player()->source()->read(buf.data(), buf.size());
    return std::all_of(buf.begin(), buf.end(), [](char ch) { return ch == 0; });
}
}  // namespace

class TestTransportService : public QObject {
    Q_OBJECT
private slots:
    void claimRendersAndPlays() {
        TransportService s;
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song", phrase(8)).ok());
        QVERIFY(s.player()->duration() > 3.0);
        QCOMPARE(s.snapshot().owner, TransportOwner::Song);
        QVERIFY(s.play().ok());
        QVERIFY(s.player()->isPlaying());
        QCOMPARE(s.snapshot().state, PlayState::Playing);
        QVERIFY(!nextReadSilent(s));  // logical playback produces audio frames
    }

    void preemptionStopsAndNotifiesFirst() {
        TransportService s;
        QVERIFY(s.claimAndLoad(TransportOwner::InstrumentPreview, "preview", "track:1", phrase(4, 72)).ok());
        QVERIFY(s.play().ok());
        QSignalSpy pre(&s, &TransportService::preempted);
        QSignalSpy own(&s, &TransportService::ownerChanged);
        QList<QString> order;
        connect(&s, &TransportService::preempted, this, [&](int) { order << "preempted"; });
        connect(&s, &TransportService::ownerChanged, this, [&](int) { order << "owner"; });
        QVERIFY(s.claimAndLoad(TransportOwner::CandidateAudition, "cand-1", "cand-1", phrase(6)).ok());
        QCOMPARE(pre.count(), 1);
        QCOMPARE(pre.at(0).at(0).toInt(), int(TransportOwner::InstrumentPreview));
        QCOMPARE(own.count(), 1);
        QCOMPARE(order, (QList<QString>{"preempted", "owner"}));
        QVERIFY(!s.player()->isPlaying());
        QCOMPARE(s.player()->position(), 0.0);
        QVERIFY(nextReadSilent(s));  // SC-003: nothing keeps sounding
        QVERIFY(s.isOwner(TransportOwner::CandidateAudition));
        QVERIFY(!s.isOwner(TransportOwner::InstrumentPreview));
    }

    void sameKeyDoesNotRerender() {
        TransportService s;
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song", phrase(8)).ok());
        QVERIFY(s.play().ok());
        s.seek(1.0);
        s.pause();
        const int renders = s.renderCount();
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song", phrase(8)).ok());
        QCOMPARE(s.renderCount(), renders);
        QCOMPARE(s.snapshot().position, 1.0);  // kept: not reloaded
        QCOMPARE(s.snapshot().state, PlayState::Paused);
    }

    void emptyCompositionRefusedPreviousKept() {
        TransportService s;
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song", phrase(8)).ok());
        QVERIFY(s.play().ok());
        Composition empty;
        auto st = s.claimAndLoad(TransportOwner::InstrumentPreview, "p", "p", empty);
        QCOMPARE(QString::fromStdString(st.error().code), QString("transport.empty"));
        QCOMPARE(s.snapshot().owner, TransportOwner::Song);
        QVERIFY(s.player()->isPlaying());
    }

    void renderFailureLeavesNoOwner() {
        TransportService s;
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song", phrase(8)).ok());
        audio::RenderOptions bad;
        bad.sampleRate = 10;  // refused by the renderer
        auto st = s.claimAndLoad(TransportOwner::CandidateAudition, "c", "c", phrase(4), bad);
        QVERIFY(!st.ok());
        QCOMPARE(s.snapshot().owner, TransportOwner::None);
        QVERIFY(!s.play().ok());
    }

    void seekPauseStopMirrorPlayer() {
        TransportService s;
        QVERIFY(s.claimAndLoad(TransportOwner::CandidateAudition, "c", "c", phrase(4)).ok());
        QVERIFY(s.play().ok());
        s.seek(1.5);
        QVERIFY(std::abs(s.player()->position() - 1.5) < 1e-3);
        s.pause();
        QVERIFY(!s.player()->isPlaying());
        QVERIFY(std::abs(s.snapshot().position - 1.5) < 1e-3);
        QVERIFY(s.play().ok());
        s.seek(1e6);  // past the end: paused at the end
        QVERIFY(!s.player()->isPlaying());
        QCOMPARE(s.snapshot().state, PlayState::Paused);
        QVERIFY(std::abs(s.snapshot().position - s.player()->duration()) < 1e-3);
        s.stop();
        QCOMPARE(s.player()->position(), 0.0);
        QCOMPARE(s.snapshot().state, PlayState::Stopped);
        QVERIFY(nextReadSilent(s));
    }

    void invalidationScopes() {
        TransportService s;
        QVERIFY(s.claimAndLoad(TransportOwner::CandidateAudition, "c", "c", phrase(4)).ok());
        QVERIFY(s.play().ok());
        s.invalidate(TransportOwner::Song);  // a song edit does not touch a candidate audition
        QVERIFY(s.player()->isPlaying());
        s.invalidateAll();  // backend change: every owner's audio is stale
        QVERIFY(!s.player()->isPlaying());
        QVERIFY(s.snapshot().stale);
        QVERIFY(nextReadSilent(s));
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song", phrase(8)).ok());
        QVERIFY(s.play().ok());
        s.invalidate(TransportOwner::Song);
        QVERIFY(!s.player()->isPlaying());
        QCOMPARE(QString::fromStdString(s.play().error().code), QString("transport.stale"));
    }

    void musicalPositionFollowsMap() {  // MG-513: bar.beat.tick of the loaded material under variable tempo and meter
        Composition c = phrase(16);
        c.timeMap.setTempoMicros(960, 1000000);  // 120 -> 60 BPM inside bar 1
        c.timeMap.setMeter(1, 7, 8);
        TransportService s;
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song", c).ok());
        QCOMPARE(QString::fromStdString(formatPosition(s.musicalPosition())), QString("1.1.0"));
        const Tick bar3 = c.timeMap.barToTick(2);
        s.seek(c.timeMap.tickToMicros(bar3).toDouble() / 1e6 + 1e-9);
        QCOMPARE(QString::fromStdString(formatPosition(s.musicalPosition())), QString("3.1.0"));
        QVERIFY(s.describe().contains("3.1.0"));
        Composition other = phrase(4);  // a different owner brings its own tempo map
        QVERIFY(s.claimAndLoad(TransportOwner::InstrumentPreview, "p", "p", other).ok());
        s.seek(1.0);  // 120 BPM, 4/4: two beats
        QCOMPARE(QString::fromStdString(formatPosition(s.musicalPosition())), QString("1.3.0"));
    }

    void stopLeavesNoBufferedAudio() {  // MG-515: no read-ahead samples of stopped material can sound afterwards
        TransportService s;
        QVERIFY(s.claimAndLoad(TransportOwner::InstrumentPreview, "p", "p", phrase(8)).ok());
        QVERIFY(s.play().ok());
        QByteArray small(4, 0);
        QCOMPARE(s.player()->source()->read(small.data(), small.size()), qint64(4));  // a tiny read must not prefetch
        s.stop();
        QVERIFY(nextReadSilent(s));
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song", phrase(4, 40)).ok());
        QVERIFY(nextReadSilent(s));  // loaded but not playing: silence, not the previous material
    }

    void stoppedAtEndIsDetected() {
        TransportService s;
        QVERIFY(s.claimAndLoad(TransportOwner::InstrumentPreview, "p", "p", phrase(1)).ok());
        QVERIFY(s.play().ok());
        QByteArray buf(int(s.player()->duration() * 44100 * 4) + 8192, 0);
        s.player()->source()->read(buf.data(), buf.size());  // drain logically
        QCOMPARE(s.snapshot().state, PlayState::Paused);
        QVERIFY(std::abs(s.snapshot().position - s.player()->duration()) < 1e-3);
    }
};

MG_QTEST_GUILESS_MAIN(test_transport_service, TestTransportService)
#include "test_transport_service.moc"
