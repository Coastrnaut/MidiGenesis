// MG-518 playback cache in the shared transport (logical playback; no audio device): repeated auditions reuse
// immutable rendered audio without rendering, edits and instrument changes miss, scopes never mix.
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/export/package.h"
#include "midigenesis/qt/meters.h"
#include "midigenesis/qt/transport.h"

using namespace mg;
using namespace mg::qt;
using mg::transport::TransportOwner;

namespace {
Composition phrase(int notes, int pitch = 60) {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track t;
    t.id = c.allocateId();
    t.role = TrackRole::Piano;
    for (int i = 0; i < notes; ++i) t.notes.push_back({c.allocateId(), Tick(i) * 480, 400, pitch + (i % 5), 90});
    c.tracks.push_back(t);
    return c;
}
class NamedBackend : public exporter::SynthBackend {
public:
    explicit NamedBackend(std::string n) : n_(std::move(n)) {}
    std::string name() const override { return n_; }
    bool available(std::string* = nullptr) const override { return true; }
    Result<audio::Buffer> render(const Composition& c, const audio::RenderOptions& o) const override { return audio::render(c, o); }

private:
    std::string n_;
};
}  // namespace

class TestTransportCache : public QObject {
    Q_OBJECT
private slots:
    void repeatedAuditionIsAHit() {  // SC-001
        TransportService s;
        const Composition song = phrase(8), cand = phrase(6, 67);
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", song).ok());
        const QByteArray first = s.player()->source()->pcm();
        QCOMPARE(s.renderCount(), 1);
        QVERIFY(s.claimAndLoad(TransportOwner::CandidateAudition, "p1", "candidate:p1:r1", cand).ok());
        QCOMPARE(s.renderCount(), 2);
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", song).ok());  // preempted song comes back
        QCOMPARE(s.renderCount(), 2);  // no render
        QCOMPARE(s.cacheHits(), 1);
        QCOMPARE(s.loadCount(), 3);
        QCOMPARE(s.player()->source()->pcm(), first);  // sample-identical
        QVERIFY(s.play().ok());
    }

    void editsAndInstrumentsMiss() {  // US2
        TransportService s;
        Composition song = phrase(8);
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", song).ok());
        s.invalidate(TransportOwner::Song);
        song.tracks[0].notes[2].velocity = 40;  // an edit
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", song).ok());
        QCOMPARE(s.renderCount(), 2);
        QCOMPARE(s.cacheHits(), 0);
        NamedBackend other("test-instrument-b");
        s.invalidate(TransportOwner::Song);
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", song, {}, &other).ok());
        QCOMPARE(s.renderCount(), 3);  // another instrument: miss
        // Same content, invalidated by a no-op change: the identical audio is reused.
        s.invalidate(TransportOwner::Song);
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", song, {}, &other).ok());
        QCOMPARE(s.renderCount(), 3);
        QCOMPARE(s.cacheHits(), 1);
    }

    void scopesNeverMix() {  // FR-002
        TransportService s;
        const Composition c = phrase(8);
        QVERIFY(s.claimAndLoad(TransportOwner::CandidateAudition, "p1", "candidate:p1:r1", c).ok());
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());  // same notes, song scope
        QCOMPARE(s.renderCount(), 2);
        QCOMPARE(s.cacheHits(), 0);
        QCOMPARE(s.renderCache()->invalidatePrefix("candidate:"), std::size_t(1));
        QCOMPARE(s.renderCache()->stats().entries, std::size_t(1));
    }

    void meterStemsUseTheCache() {
        TransportService s;
        MeterService m(&s);
        Composition c = phrase(8);
        Track b = c.tracks[0];
        b.id = c.allocateId();
        for (auto& n : b.notes) n.id = c.allocateId();
        c.tracks.push_back(b);
        QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song|", c).ok());
        QVERIFY(m.measure(c, {}).ok());
        const auto after1 = s.renderCache()->stats();
        QVERIFY(m.measure(c, {}).ok());
        const auto after2 = s.renderCache()->stats();
        QCOMPARE(after2.hits, after1.hits + 2);  // both stems reused
        QCOMPARE(after2.inserts, after1.inserts);
        QVERIFY(m.measured());
    }
};

MG_QTEST_GUILESS_MAIN(test_transport_cache, TestTransportCache)
#include "test_transport_cache.moc"
