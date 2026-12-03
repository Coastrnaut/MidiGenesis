// MG-519 chunked rendering and streaming (core): region renders are exact slices of the whole render, the stream
// starts without rendering everything, never blocks the reader, reports startup waits and underruns, cancels
// promptly and stays within its memory bound. Latency values are measurements on this host, not targets.
#include "mg_test_main.h"
#include <QtTest>

#include <atomic>
#include <chrono>
#include <thread>

#include "midigenesis/export/audio.h"
#include "midigenesis/export/streaming.h"

using namespace mg;
using namespace mg::exporter;

namespace {
Composition song(int bars, bool drums = true) {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track lead;
    lead.id = c.allocateId();
    lead.program = 81;
    for (int i = 0; i < bars * 4; ++i) lead.notes.push_back({c.allocateId(), Tick(i) * 480, 700, 60 + (i * 5) % 17, 70 + i % 40});
    c.tracks.push_back(lead);
    if (drums) {
        Track d;
        d.id = c.allocateId();
        d.channel = kPercussionChannel;
        d.role = TrackRole::Drums;
        for (int i = 0; i < bars * 8; ++i) d.notes.push_back({c.allocateId(), Tick(i) * 240, 120, (i % 4 == 0) ? 36 : (i % 4 == 2 ? 38 : 42), 100});
        c.tracks.push_back(d);
    }
    return c;
}
std::vector<float> drain(ChunkStream& s, std::size_t block = 4096, int maxMs = 20000) {
    std::vector<float> out;
    std::vector<float> buf(block * 2);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(maxMs);
    while (std::chrono::steady_clock::now() < deadline) {
        auto r = s.read(buf.data(), block);
        out.insert(out.end(), buf.begin(), buf.begin() + std::ptrdiff_t(r.audioFrames * 2));
        if (r.ended) break;
        if (r.audioFrames == 0) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return out;
}
}  // namespace

class TestChunkedRender : public QObject {
    Q_OBJECT
private slots:
    void regionsAreExactSlices() {  // FR-002, SC-002
        const Composition c = song(4);
        audio::RenderOptions opt;
        auto whole = audio::render(c, opt);
        QVERIFY(whole.ok());
        auto frames = audio::renderFrames(c, opt);
        QVERIFY(frames.ok());
        QCOMPARE(frames.value(), whole.value().frames());
        // Starts in the middle of notes, at 0, near the end, and a region past the end.
        for (std::size_t first : {std::size_t(0), std::size_t(1), std::size_t(12345), std::size_t(44100 * 3 + 17), frames.value() - 10}) {
            const std::size_t count = 30000;
            auto part = audio::renderRegion(c, opt, first, count);
            QVERIFY(part.ok());
            const std::size_t n = std::min(count, frames.value() - first);
            QCOMPARE(part.value().frames(), n);
            int diffs = 0;
            for (std::size_t i = 0; i < n * 2; ++i) diffs += part.value().samples[i] != whole.value().samples[first * 2 + i];
            QVERIFY2(diffs == 0, qPrintable(QString("region at %1: %2 differing samples").arg(first).arg(diffs)));
        }
        QCOMPARE(audio::renderRegion(c, opt, frames.value() + 5, 10).value().frames(), std::size_t(0));
        audio::RenderOptions bad = opt;
        bad.sampleRate = 100;
        QCOMPARE(audio::renderFrames(c, bad).error().code, std::string("audio.bad_rate"));
        bad = opt;
        bad.maxSeconds = 1.0;
        QCOMPARE(audio::renderFrames(c, bad).error().code, std::string("audio.too_long"));
    }

    void streamEqualsWholeRender() {  // SC-002
        const Composition c = song(6);
        audio::RenderOptions opt;
        StreamOptions so;
        so.chunkSeconds = 0.5;
        auto s = makeSongStream(c, opt, so);
        QVERIFY(s.ok());
        s.value()->start(0);
        const auto got = drain(*s.value());
        const auto whole = audio::render(c, opt).value();
        QCOMPARE(got.size(), whole.samples.size());
        QVERIFY(got == whole.samples);
        QVERIFY(s.value()->waitFor([](const StreamStats& st) { return st.finished; }, 5000));
    }

    void startDoesNotWaitForTheRender() {  // SC-001, FR-001
        const Composition c = song(16);
        StreamOptions so;
        so.chunkSeconds = 0.5;
        so.beforeChunk = [](std::size_t) { std::this_thread::sleep_for(std::chrono::milliseconds(40)); };
        auto s = makeSongStream(c, {}, so).value();
        const auto t0 = std::chrono::steady_clock::now();
        s->start(0);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        const auto st = s->stats();
        QVERIFY(!st.finished);
        QVERIFY(st.chunksRendered * s->chunkFrames() < s->totalFrames());
        QVERIFY2(ms < 1000.0, qPrintable(QString::number(ms)));
        s->cancel();
    }

    void cancelStopsPromptly() {  // SC-003, FR-004
        const Composition c = song(32);
        StreamOptions so;
        so.chunkSeconds = 0.25;
        std::atomic<int> calls{0};
        so.beforeChunk = [&](std::size_t) { ++calls; std::this_thread::sleep_for(std::chrono::milliseconds(20)); };
        auto s = makeSongStream(c, {}, so).value();
        s->start(0);
        QVERIFY(s->waitFor([](const StreamStats& st) { return st.chunksRendered >= 1; }, 5000));
        const auto t0 = std::chrono::steady_clock::now();
        s->cancel();
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        QVERIFY2(ms < 2000.0, qPrintable(QString::number(ms)));
        QVERIFY(!s->running());
        QVERIFY(s->stats().cancelled);
        const int after = calls.load();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        QCOMPARE(calls.load(), after);  // no chunk produced after cancel
        std::vector<float> buf(512 * 2, 1.0f);
        auto r = s->read(buf.data(), 512);
        QCOMPARE(r.audioFrames, std::size_t(0));
        QVERIFY(std::all_of(buf.begin(), buf.end(), [](float x) { return x == 0.0f; }));
        // Destruction while running joins the worker.
        auto t = makeSongStream(c, {}, so).value();
        t->start(0);
        t.reset();
    }

    void underrunsAreReportedAndThePlayheadStalls() {  // FR-005, FR-006
        const Composition c = song(8, false);
        StreamOptions so;
        so.chunkSeconds = 0.1;
        std::atomic<bool> slow{false};
        so.beforeChunk = [&](std::size_t first) {
            if (first == 0) std::this_thread::sleep_for(std::chrono::milliseconds(60));  // startup wait
            if (slow) std::this_thread::sleep_for(std::chrono::milliseconds(80));
        };
        auto s = makeSongStream(c, {}, so).value();
        s->start(0);
        std::vector<float> buf(1024 * 2);
        auto r = s->read(buf.data(), 1024);  // before the first chunk: startup wait, not an underrun
        QCOMPARE(r.audioFrames, std::size_t(0));
        QCOMPARE(s->position(), std::size_t(0));
        QVERIFY(s->stats().startupFrames >= 1024);
        QCOMPARE(s->stats().underruns, std::size_t(0));
        QVERIFY(s->waitFor([](const StreamStats& st) { return st.chunksRendered >= 4; }, 5000));
        slow = true;
        // Read faster than the slowed renderer: underruns are counted; the position never jumps over silence.
        std::size_t delivered = 0;
        for (int i = 0; i < 200 && s->stats().underruns == 0; ++i) delivered += s->read(buf.data(), 1024).audioFrames;
        const auto st = s->stats();
        QVERIFY(st.underruns >= 1);
        QVERIFY(st.underrunFrames >= 1);
        QCOMPARE(s->position(), delivered);  // stalled: only real audio advanced the playhead
        s->cancel();
        // A render error ends the stream with the error code.
        ChunkStream err([](std::size_t first, std::size_t n) -> Result<audio::Buffer> {
            if (first > 0) return Result<audio::Buffer>::fail("audio.synthetic_failure", "test");
            audio::Buffer b;
            b.samples.assign(n * 2, 0.25f);
            return b;
        }, 44100 * 3, 44100, 2, StreamOptions{0.5, 2, {}});
        err.start(0);
        QVERIFY(err.waitFor([](const StreamStats& x) { return !x.error.empty(); }, 5000));
        QCOMPARE(err.stats().error, std::string("audio.synthetic_failure"));
        std::vector<float> big(44100 * 2);
        auto a = err.read(big.data(), 44100);
        QCOMPARE(a.audioFrames, std::size_t(22050));  // the one good chunk
        auto b = err.read(big.data(), 44100);
        QVERIFY(b.ended);
    }

    void latencyMeasuredAndMemoryBounded() {  // SC-004, SC-005
        const Composition c = song(32);
        StreamOptions so;
        so.chunkSeconds = 0.5;
        so.chunksAhead = 3;
        auto s = makeSongStream(c, {}, so).value();
        s->start(0);
        QVERIFY(s->waitFor([](const StreamStats& st) { return st.chunksRendered >= 3; }, 10000));
        std::this_thread::sleep_for(std::chrono::milliseconds(100));  // the worker must stop at the bound
        auto st = s->stats();
        QVERIFY(st.firstChunkMs >= 0.0);
        qInfo("MG-519 measured first-chunk latency on this host: %.3f ms (chunk %.2f s)", st.firstChunkMs, so.chunkSeconds);
        QVERIFY(st.peakBufferedFrames <= std::size_t(so.chunksAhead) * s->chunkFrames());
        QCOMPARE(st.chunksRendered, std::size_t(so.chunksAhead));  // waits for the reader
        drain(*s);
        st = s->stats();
        QVERIFY(st.finished);
        QVERIFY(st.peakBufferedFrames <= std::size_t(so.chunksAhead) * s->chunkFrames());
        QVERIFY(s->maxBufferedFrames() == std::size_t(so.chunksAhead + 1) * s->chunkFrames());
    }
};

MG_QTEST_GUILESS_MAIN(test_chunked_render, TestChunkedRender)
#include "test_chunked_render.moc"
