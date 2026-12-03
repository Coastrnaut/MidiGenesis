// MG-512 transport state machine (Qt-free core, exercised through QtTest): one owner at a time, preemption notices,
// identical seek/pause/stop semantics for every owner kind, clamping, stale refusal and end-of-material detection.
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/core/transport.h"

using namespace mg::transport;

namespace {
const TransportOwner kOwners[] = {TransportOwner::Song, TransportOwner::InstrumentPreview, TransportOwner::CandidateAudition};
const TransportOwner kAll[] = {TransportOwner::None, TransportOwner::Song, TransportOwner::InstrumentPreview, TransportOwner::CandidateAudition};

int count(const TransportState& t, TransportEvent::Kind k, TransportOwner o) {
    int n = 0;
    for (const auto& e : t.events())
        if (e.kind == k && e.owner == o) ++n;
    return n;
}
}  // namespace

class TestTransportState : public QObject {
    Q_OBJECT
private slots:
    void namesAreStable() {
        QCOMPARE(QString(ownerName(TransportOwner::None)), QString("none"));
        QCOMPARE(QString(ownerName(TransportOwner::Song)), QString("song"));
        QCOMPARE(QString(ownerName(TransportOwner::InstrumentPreview)), QString("instrument_preview"));
        QCOMPARE(QString(ownerName(TransportOwner::CandidateAudition)), QString("candidate_audition"));
        QCOMPARE(QString(playStateName(PlayState::Paused)), QString("paused"));
    }

    void ownerTransitionMatrix() {  // SC-001: every (from, to) pair leaves exactly one owner and one preempted notice
        for (auto from : kAll) {
            for (auto to : kAll) {
                TransportState t;
                if (from != TransportOwner::None) {
                    QVERIFY(t.claim(from, "a", "k1", 4.0).ok());
                    QVERIFY(t.play().ok());
                }
                auto st = t.claim(to, "b", "k2", 3.0);
                if (to == TransportOwner::None) {
                    QVERIFY(!st.ok());
                    QCOMPARE(QString::fromStdString(st.error().code), QString("transport.bad_owner"));
                    QCOMPARE(t.snapshot().owner, from);  // refusal leaves the state unchanged
                    continue;
                }
                QVERIFY(st.ok());
                QCOMPARE(t.snapshot().owner, to);
                QCOMPARE(t.snapshot().state, PlayState::Stopped);
                QCOMPARE(t.snapshot().position, 0.0);
                QCOMPARE(t.snapshot().duration, 3.0);
                const int pre = from != TransportOwner::None && from != to ? 1 : 0;
                QCOMPARE(count(t, TransportEvent::Kind::Preempted, from), pre);
            }
        }
    }

    void emptyClaimRefusedAndPreviousKept() {
        TransportState t;
        QVERIFY(t.claim(TransportOwner::Song, "song", "s", 5.0).ok());
        QVERIFY(t.play().ok());
        auto st = t.claim(TransportOwner::InstrumentPreview, "p", "p", 0.0);
        QCOMPARE(QString::fromStdString(st.error().code), QString("transport.empty"));
        QCOMPARE(t.snapshot().owner, TransportOwner::Song);
        QCOMPARE(t.snapshot().state, PlayState::Playing);
        QCOMPARE(count(t, TransportEvent::Kind::Preempted, TransportOwner::Song), 0);
    }

    void identicalScriptForEveryOwner() {  // SC-002
        std::vector<std::vector<double>> traces;
        for (auto o : kOwners) {
            TransportState t;
            std::vector<double> tr;
            QVERIFY(t.claim(o, "x", "k", 4.0).ok());
            QVERIFY(t.play().ok());
            t.seek(1.5);
            tr.push_back(t.snapshot().position);
            t.pause();
            tr.push_back(double(int(t.snapshot().state)));
            tr.push_back(t.snapshot().position);
            QVERIFY(t.play().ok());
            tr.push_back(t.snapshot().position);  // resumes where paused
            t.stop();
            tr.push_back(double(int(t.snapshot().state)));
            tr.push_back(t.snapshot().position);
            QVERIFY(t.play().ok());
            t.seek(10.0);  // clamped, at the end, not playing
            tr.push_back(t.snapshot().position);
            tr.push_back(double(int(t.snapshot().state)));
            t.seek(-2.0);
            tr.push_back(t.snapshot().position);
            traces.push_back(tr);
        }
        QCOMPARE(traces[0], (std::vector<double>{1.5, double(int(PlayState::Paused)), 1.5, 1.5, double(int(PlayState::Stopped)), 0.0, 4.0,
                                                 double(int(PlayState::Paused)), 0.0}));
        QCOMPARE(traces[1], traces[0]);
        QCOMPARE(traces[2], traces[0]);
    }

    void playFromEndRestarts() {
        TransportState t;
        QVERIFY(t.claim(TransportOwner::Song, "", "k", 2.0).ok());
        t.seek(2.0);
        QVERIFY(t.play().ok());
        QCOMPARE(t.snapshot().position, 0.0);
        QCOMPARE(t.snapshot().state, PlayState::Playing);
    }

    void nothingLoadedAndNoOps() {
        TransportState t;
        QCOMPARE(QString::fromStdString(t.play().error().code), QString("transport.nothing_loaded"));
        t.pause();
        t.seek(3.0);
        t.stop();
        QCOMPARE(t.snapshot().owner, TransportOwner::None);
        QCOMPARE(t.snapshot().position, 0.0);
    }

    void loopRules() {
        TransportState t;
        QVERIFY(t.claim(TransportOwner::CandidateAudition, "c", "k", 8.0).ok());
        t.setLoop(2.0, 6.0);
        QCOMPARE(t.snapshot().loopStart, 2.0);
        QCOMPARE(t.snapshot().loopEnd, 6.0);
        t.setLoop(5.0, 5.0);  // end not after start: disabled
        QCOMPARE(t.snapshot().loopEnd, 0.0);
        t.setLoop(-1.0, 20.0);  // clamped
        QCOMPARE(t.snapshot().loopStart, 0.0);
        QCOMPARE(t.snapshot().loopEnd, 8.0);
        QVERIFY(t.claim(TransportOwner::Song, "s", "s", 3.0).ok());  // a claim clears the loop
        QCOMPARE(t.snapshot().loopEnd, 0.0);
    }

    void staleRefusedUntilReclaimed() {
        TransportState t;
        QVERIFY(t.claim(TransportOwner::Song, "song", "song", 5.0).ok());
        QVERIFY(t.play().ok());
        QVERIFY(t.isCurrent(TransportOwner::Song, "song"));
        t.invalidate(TransportOwner::InstrumentPreview);  // not the owner: no effect
        QCOMPARE(t.snapshot().state, PlayState::Playing);
        t.invalidate(TransportOwner::Song);
        QVERIFY(t.snapshot().stale);
        QCOMPARE(t.snapshot().state, PlayState::Stopped);
        QVERIFY(!t.isCurrent(TransportOwner::Song, "song"));
        QCOMPARE(QString::fromStdString(t.play().error().code), QString("transport.stale"));
        QVERIFY(t.claim(TransportOwner::Song, "song", "song", 5.0).ok());
        QVERIFY(!t.snapshot().stale);
        QCOMPARE(count(t, TransportEvent::Kind::Preempted, TransportOwner::Song), 0);  // same owner re-claims
        t.invalidateAll();
        QVERIFY(t.snapshot().stale);
    }

    void releaseOnlyByOwner() {
        TransportState t;
        QVERIFY(t.claim(TransportOwner::InstrumentPreview, "p", "p", 1.0).ok());
        t.release(TransportOwner::Song);
        QCOMPARE(t.snapshot().owner, TransportOwner::InstrumentPreview);
        t.release(TransportOwner::InstrumentPreview);
        QCOMPARE(t.snapshot().owner, TransportOwner::None);
        QCOMPARE(count(t, TransportEvent::Kind::Released, TransportOwner::InstrumentPreview), 1);
    }

    void syncDetectsEnd() {
        TransportState t;
        QVERIFY(t.claim(TransportOwner::Song, "s", "s", 3.0).ok());
        QVERIFY(t.play().ok());
        t.sync(1.25, true);
        QCOMPARE(t.snapshot().position, 1.25);
        QCOMPARE(t.snapshot().state, PlayState::Playing);
        t.sync(3.0, false);  // the player ran out
        QCOMPARE(t.snapshot().state, PlayState::Paused);
        QCOMPARE(t.snapshot().position, 3.0);
        QCOMPARE(count(t, TransportEvent::Kind::Ended, TransportOwner::Song), 1);
        t.sync(99.0, false);  // clamped, no second end event
        QCOMPARE(t.snapshot().position, 3.0);
        QCOMPARE(count(t, TransportEvent::Kind::Ended, TransportOwner::Song), 1);
    }

    void lastClaimWinsWithOneNoticeEach() {
        TransportState t;
        QVERIFY(t.claim(TransportOwner::Song, "", "a", 1.0).ok());
        QVERIFY(t.claim(TransportOwner::InstrumentPreview, "", "b", 1.0).ok());
        QVERIFY(t.claim(TransportOwner::CandidateAudition, "", "c", 1.0).ok());
        QCOMPARE(count(t, TransportEvent::Kind::Preempted, TransportOwner::Song), 1);
        QCOMPARE(count(t, TransportEvent::Kind::Preempted, TransportOwner::InstrumentPreview), 1);
        QCOMPARE(count(t, TransportEvent::Kind::Preempted, TransportOwner::CandidateAudition), 0);
        QCOMPARE(t.snapshot().owner, TransportOwner::CandidateAudition);
    }
};

MG_QTEST_APPLESS_MAIN(test_transport_state, TestTransportState)
#include "test_transport_state.moc"
