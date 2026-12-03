// MG-519 streaming preview through the shared transport (logical playback: no audio device is opened, so nothing
// here measures device output). Long oscillator songs stream from a worker; every transport operation that ends or
// moves playback cancels the worker; meters refuse streamed audio instead of guessing.
#include "mg_test_main.h"
#include <QtTest>
#include <chrono>
#include <thread>

#include "midigenesis/qt/meters.h"
#include "midigenesis/qt/transport.h"

using namespace mg;
using namespace mg::qt;
using mg::transport::TransportOwner;

namespace {
Composition longSong(double seconds) {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track t;
    t.id = c.allocateId();
    const int beats = int(seconds * 2);
    for (int i = 0; i < beats; ++i) t.notes.push_back({c.allocateId(), Tick(i) * 480, 400, 55 + (i * 3) % 19, 80});
    c.tracks.push_back(t);
    return c;
}
// Pulls the whole stream through the player's QIODevice (the same path the audio sink uses).
QByteArray pull(TransportService& s, int maxMs = 30000) {
    QByteArray all;
    QByteArray buf(8192, 0);
    auto* src = s.player()->source();
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(maxMs);
    while (src->playing() && std::chrono::steady_clock::now() < deadline) {
        const qint64 before = src->frame();
        src->read(buf.data(), buf.size());
        const qint64 frames = src->frame() - before;
        all.append(buf.constData(), int(frames * 4));
        if (frames == 0) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return all;
}
}  // namespace

class TestStreamingPreview : public QObject {
    Q_OBJECT
private slots:
    void longSongStreamsAndEqualsTheWholeRender() {  // US1, SC-001, SC-002
        TransportService s;
        const Composition c = longSong(90);
        const auto t0 = std::chrono::steady_clock::now();
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        QVERIFY(s.isStreaming());
        QVERIFY(s.player()->duration() > 90.0);
        QVERIFY(s.play().ok());
        QVERIFY(s.player()->source()->stream()->running() || s.streamStats().finished);
        qInfo("MG-519 claimAndLoad of a 90 s song returned after %.2f ms (streaming; measurement on this host)", ms);
        const QByteArray streamed = pull(s);
        // Oracle: the whole render converted exactly like the non-streaming player.
        PreviewPlayer whole;
        QVERIFY(whole.load(c).ok());
        QCOMPARE(streamed.size(), whole.source()->pcm().size());
        QVERIFY(streamed == whole.source()->pcm());
        const auto st = s.streamStats();
        QVERIFY(st.finished);
        QVERIFY(st.firstChunkMs >= 0.0);
        QVERIFY(s.describe().contains("streaming"));
    }

    void shortSongIsNotStreamed() {
        TransportService s;
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", longSong(10)).ok());
        QVERIFY(!s.isStreaming());
        TransportService t;
        t.setStreamingThreshold(0.0);  // disabled
        QVERIFY(t.claimAndLoad(TransportOwner::Song, "song", "song|", longSong(90)).ok());
        QVERIFY(!t.isStreaming());
    }

    void everyStopPathCancelsTheWorker() {  // US2, FR-004
        const Composition c = longSong(120);
        auto running = [](TransportService& s) { return s.player()->source()->stream() && s.player()->source()->stream()->running(); };
        {
            TransportService s;
            QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
            QVERIFY(s.play().ok());
            s.stop();
            QVERIFY(!running(s));
            QCOMPARE(s.player()->position(), 0.0);
        }
        {
            TransportService s;
            QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
            QVERIFY(s.play().ok());
            s.seek(60.0);  // restarts at the new position
            QVERIFY(s.player()->source()->stream()->position() >= std::size_t(60 * 44100));
            s.pause();
            s.seek(10.0);  // paused: cancelled until play
            QVERIFY(!running(s));
            QVERIFY(s.play().ok());
            QVERIFY(running(s) || s.streamStats().finished);
        }
        {
            TransportService s;
            QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
            QVERIFY(s.play().ok());
            auto stream = s.player()->source()->stream();
            QVERIFY(s.claimAndLoad(TransportOwner::InstrumentPreview, "preview", "p", longSong(2)).ok());  // preempts
            QVERIFY(!stream->running());
            QVERIFY(!s.isStreaming());
        }
        {
            TransportService s;
            QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
            QVERIFY(s.play().ok());
            auto stream = s.player()->source()->stream();
            s.invalidate(TransportOwner::Song);
            QVERIFY(!stream->running());
        }
        {
            TransportService s;
            QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
            QVERIFY(s.play().ok());
            auto stream = s.player()->source()->stream();
            s.release(TransportOwner::Song);
            QVERIFY(!stream->running());
        }
        std::shared_ptr<exporter::ChunkStream> kept;
        {
            TransportService s;  // destruction while streaming joins the worker
            QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
            QVERIFY(s.play().ok());
            kept = s.player()->source()->stream();
        }
        QVERIFY(!kept->running());
    }

    void loopRestartsTheStream() {  // spec clarification: the loop end restarts the stream at the loop start
        TransportService s;
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", longSong(90)).ok());
        s.setLoop(1.0, 2.0);
        s.seek(1.0);
        QVERIFY(s.play().ok());
        auto* src = s.player()->source();
        QByteArray buf(8192, 0);
        qint64 maxFrame = 0;
        int wraps = 0;
        qint64 last = src->frame();
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(20);
        while (wraps < 3 && std::chrono::steady_clock::now() < deadline) {
            src->read(buf.data(), buf.size());
            const qint64 f = src->frame();
            if (f < last) ++wraps;
            if (f == last) std::this_thread::sleep_for(std::chrono::milliseconds(1));  // waiting for a chunk
            last = f;
            maxFrame = std::max(maxFrame, f);
            QVERIFY(f >= 44100 && f <= 2 * 44100);
        }
        QVERIFY2(wraps >= 3, qPrintable(QString::number(wraps)));
        QVERIFY(maxFrame <= 2 * 44100);
        QVERIFY(src->playing());
    }

    void metersRefuseStreamedAudio() {  // MG-517 consistency: no level without the full played PCM
        TransportService s;
        MeterService m(&s);
        const Composition c = longSong(90);
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
        QCOMPARE(m.measure(c, {}).error().code, std::string("meters.streaming"));
        QVERIFY(!m.reading().valid);
    }
};

MG_QTEST_GUILESS_MAIN(test_streaming_preview, TestStreamingPreview)
#include "test_streaming_preview.moc"
