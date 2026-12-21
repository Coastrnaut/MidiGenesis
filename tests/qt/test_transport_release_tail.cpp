// MG-2549: when the note audition (or a candidate audition) takes the transport while the song is in its release tail,
// the song stops where its playhead actually is (read from the player, not a stale value), the log records that cut
// point and its release-tail mark, and the audition holds the transport from 0 with only its own audio loaded.
// Logical playback: samples are pulled from the player's source as an audio sink would; no device is opened.
#include "mg_test_main.h"
#include <QtTest>
#include <algorithm>

#include "midigenesis/qt/transport.h"

using namespace mg;
using namespace mg::qt;
using mg::transport::PlayState;
using mg::transport::TransportEvent;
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
// Pulls `seconds` of audio from the player's source, as a running sink would (the transport state is not synced).
void pull(TransportService& s, double seconds) {
    auto* src = s.player()->source();
    QByteArray buf(int(seconds * src->sampleRate()) * src->channels() * 2, '\0');
    src->read(buf.data(), buf.size());
}
const TransportEvent* lastOf(const TransportService& s, TransportEvent::Kind k, TransportOwner o) {
    const auto& ev = s.events();
    for (auto it = ev.rbegin(); it != ev.rend(); ++it)
        if (it->kind == k && it->owner == o) return &*it;
    return nullptr;
}
bool nextReadSilent(TransportService& s) {
    QByteArray buf(8192, '\x7f');
    s.player()->source()->read(buf.data(), buf.size());
    return std::all_of(buf.begin(), buf.end(), [](char ch) { return ch == 0; });
}
}  // namespace

class TestTransportReleaseTail : public QObject {
    Q_OBJECT
private slots:
    void tailCutAtPlayerPosition();
    void beforeTailNotMarked();
    void pausedInTailAndCandidate();
    void reclaimAndContentEnd();
};

void TestTransportReleaseTail::tailCutAtPlayerPosition() {
    TransportService s;
    const Composition song = phrase(4);  // notes end at 3*0.5 + 400/480*0.5 s
    QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song", song).ok());
    const double end = contentEndSeconds(song);
    QVERIFY(std::abs(end - (1.5 + 400.0 / 960.0)) < 1e-9);
    QCOMPARE(s.snapshot().contentEnd, end);
    QVERIFY2(s.player()->duration() > end + 0.6, "the render has a release tail after the last note");
    s.seek(end + 0.2);
    QVERIFY(s.play().ok());
    pull(s, 0.3);  // the player moves on to end + 0.5 s; the transport state has not read it yet
    const double real = s.player()->position();
    QVERIFY(real > end + 0.45);

    QVERIFY(s.claimAndLoad(TransportOwner::InstrumentPreview, "preview", "note:62", phrase(1, 62)).ok());
    const TransportEvent* pre = lastOf(s, TransportEvent::Kind::Preempted, TransportOwner::Song);
    QVERIFY(pre);
    const double frame = 1.0 / 44100.0;
    QVERIFY2(std::abs(pre->position - real) <= frame, qPrintable(QString("cut %1, player %2").arg(pre->position).arg(real)));
    QVERIFY(pre->releaseTail);
    const TransportEvent* stop = lastOf(s, TransportEvent::Kind::Stopped, TransportOwner::Song);
    QVERIFY(stop && std::abs(stop->position - real) <= frame && stop->releaseTail);

    const auto snap = s.snapshot();
    QCOMPARE(snap.owner, TransportOwner::InstrumentPreview);
    QCOMPARE(snap.position, 0.0);
    QCOMPARE(snap.state, PlayState::Stopped);
    QVERIFY(!s.player()->isPlaying());
    QVERIFY(s.player()->duration() < 2.0);  // only the audition's audio is loaded
    QVERIFY(nextReadSilent(s));               // nothing of the song keeps sounding
}

void TestTransportReleaseTail::beforeTailNotMarked() {
    TransportService s;
    QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song", phrase(8)).ok());
    QVERIFY(s.play().ok());
    pull(s, 1.0);
    const double real = s.player()->position();
    QVERIFY(real < s.snapshot().contentEnd);
    QVERIFY(s.claimAndLoad(TransportOwner::InstrumentPreview, "preview", "note:60", phrase(1)).ok());
    const TransportEvent* pre = lastOf(s, TransportEvent::Kind::Preempted, TransportOwner::Song);
    QVERIFY(pre);
    QVERIFY(std::abs(pre->position - real) <= 1.0 / 44100.0);
    QVERIFY(!pre->releaseTail);
}

void TestTransportReleaseTail::pausedInTailAndCandidate() {
    TransportService s;
    const Composition song = phrase(4);
    QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song", song).ok());
    const double end = contentEndSeconds(song);
    s.seek(end + 0.3);
    QVERIFY(s.play().ok());
    s.pause();
    QVERIFY(s.claimAndLoad(TransportOwner::CandidateAudition, "cand-1", "cand-1", phrase(2, 67)).ok());
    const TransportEvent* pre = lastOf(s, TransportEvent::Kind::Preempted, TransportOwner::Song);
    QVERIFY(pre);
    QVERIFY(std::abs(pre->position - (end + 0.3)) <= 1.0 / 44100.0);
    QVERIFY(pre->releaseTail);
    QCOMPARE(s.snapshot().owner, TransportOwner::CandidateAudition);
    QCOMPARE(s.snapshot().position, 0.0);
}

void TestTransportReleaseTail::reclaimAndContentEnd() {
    TransportService s;
    const Composition song = phrase(4);
    QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song", song).ok());
    const auto before = s.events().size();
    QVERIFY(s.claimAndLoad(TransportOwner::Song, "song", "song", song).ok());  // MG-512: current material, no reload
    QCOMPARE(s.events().size(), before);
    // Exactly at the content end is not in the tail; muted tracks do not count.
    transport::TransportState st;
    QVERIFY(st.claim(TransportOwner::Song, "s", "k", 3.0, 2.0).ok());
    st.seek(2.0);
    QVERIFY(!st.events().back().releaseTail);
    st.seek(2.001);
    QVERIFY(st.events().back().releaseTail);
    QVERIFY(st.claim(TransportOwner::Song, "s", "k2", 3.0).ok());  // no content end given: equals the duration
    QCOMPARE(st.snapshot().contentEnd, 3.0);
    Composition m = phrase(4);
    Track extra;
    extra.id = m.allocateId();
    extra.muted = true;
    extra.notes.push_back({m.allocateId(), 4800, 480, 60, 90});
    m.tracks.push_back(extra);
    QCOMPARE(contentEndSeconds(m), contentEndSeconds(song));
}

MG_QTEST_MAIN(test_transport_release_tail, TestTransportReleaseTail)
#include "test_transport_release_tail.moc"
