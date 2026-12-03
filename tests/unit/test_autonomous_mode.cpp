// MG-369 autonomous mode on the in-memory reference store: nothing starts before the person's explicit start; requests
// are bounded by count, elapsed time and counted cost (journal rows; refusal recorded once and persisted); safe results
// are staged on the draft with a checkpoint each, locked material is held, hold_all holds everything; main changes only
// by the person's promotion. Scripted fixtures only; nothing is sent to any provider.
#include "mg_test_main.h"
#include <QtTest>

#include <memory>
#include <optional>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::orch;

namespace {
std::string digest(int n) {
    std::string s(64, '0');
    s[63] = static_cast<char>('0' + (n % 10));
    s[62] = static_cast<char>('a' + (n % 6));
    return s;
}

struct Rig {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::shared_ptr<std::int64_t> clockMs = std::make_shared<std::int64_t>(1700000000000);
    std::optional<ws::WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<ws::RequestJournal> journal;
    std::optional<AutonomousMode> autonomy;
    std::optional<ws::DocumentBridge> mainPerson, draftPerson;
    ws::SessionId sid;
    Rig() {
        auto clock = [c = clockMs] { return ws::UtcTime{*c}; };
        song.emplace(ws::WorkspaceService::create(store, "auto", ids).take());
        mainPerson.emplace(ws::DocumentBridge::attach(*song).take());
        if (!mainPerson->edit(mgtest::modeSong(), "seed").ok()) qFatal("seed failed");
        if (!song->createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) qFatal("branch failed");
        draftPerson.emplace(ws::DocumentBridge::attach(*song, "draft-auto").take());
        sessions.emplace(store, ids, clock);
        journal.emplace(store, ids, clock);
        autonomy.emplace(*song, *sessions, *journal, ids, clock);
        sid = mgtest::createModeSession(*sessions, ws::SessionMode::Autonomous, "draft-auto").take();
    }
    void advance(std::int64_t seconds) { *clockMs += seconds * 1000; }
    mgtest::Mover gated() {
        return [this](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = autonomy->transition(t, from, n, to, a, "auto test");
            if (!r.ok()) return r.error();
            return okStatus();
        };
    }
    Status move(const std::string& key, TaskState to, const TaskActor& a = TaskActor::systemActor()) {
        return mgtest::moveTask(*sessions, sid, key, to, a, gated());
    }
    std::string token(const char* b) { return song->snapshot(b).take().token.str(); }
    // The dispatcher's step: admit, then record the request intent (MG-340).
    Status request(const std::string& key, std::int64_t reserve, int n) {
        auto a = autonomy->admit(sid, reserve);
        if (!a.ok()) return a.error();
        auto in = journal->recordIntent(ws::IntentInput{mgtest::taskId(*sessions, sid, key), reserve, true, digest(n), std::nullopt, std::nullopt,
                                                         std::nullopt});
        if (!in.ok()) return in.error();
        return okStatus();
    }
};
}  // namespace

class TestAutonomousMode : public QObject {
    Q_OBJECT
private slots:
    void limitsAreValidated() {
        static_assert(kMaxAutoRequests == 10000);
        static_assert(kMaxAutoSeconds == 604800);
        QVERIFY(validateLimits({0, 1, 0}).ok());
        QVERIFY(validateLimits({10000, 604800, 1000000000}).ok());
        QCOMPARE(validateLimits({-1, 60, 0}).error().code, std::string("orch.auto.limits"));
        QCOMPARE(validateLimits({1, 0, 0}).error().code, std::string("orch.auto.limits"));
        QCOMPARE(validateLimits({1, 604801, 0}).error().code, std::string("orch.auto.limits"));
        QCOMPARE(validateLimits({10001, 60, 0}).error().code, std::string("orch.auto.limits"));
        QCOMPARE(validateLimits({1, 60, 1000000001}).error().code, std::string("orch.auto.limits"));
    }

    void nothingRunsBeforeTheExplicitStart() {
        Rig r;
        QCOMPARE(r.move("form@song", TaskState::Ready).error().code, std::string("orch.auto.not_started"));
        QCOMPARE(r.autonomy->admit(r.sid, 0).error().code, std::string("orch.auto.not_started"));
        QCOMPARE(r.autonomy->start(r.sid, {3, 600, 0}, AcceptancePolicy::StageValid, TaskActor::agent("lead_composer"), "").error().code,
                 std::string("orch.auto.not_permitted"));
        QCOMPARE(r.autonomy->start(r.sid, {3, 0, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "").error().code,
                 std::string("orch.auto.limits"));
        auto st = r.autonomy->start(r.sid, {3, 600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "draft the whole song");
        QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
        QCOMPARE(st.value().version, 1u);
        QVERIFY(r.move("form@song", TaskState::Ready).ok());
        auto status = r.autonomy->status(r.sid).take();
        QVERIFY(status.start.has_value());
        QCOMPARE(status.start->policy, AcceptancePolicy::StageValid);
        QCOMPARE(status.decisions.size(), std::size_t{1});  // the start is the person's plan approval
        QCOMPARE(status.decisions.front().subject, DecisionSubject::Plan);
    }

    void callLimitStopsAndPersists() {
        Rig r;
        QVERIFY(r.autonomy->start(r.sid, {3, 3600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "").ok());
        for (int i = 0; i < 3; ++i) QVERIFY(r.request("form@song", 0, i).ok());
        auto fourth = r.request("form@song", 0, 4);
        QCOMPARE(fourth.error().code, std::string("orch.auto.limit"));
        QVERIFY(QString::fromStdString(fourth.error().message).contains("calls"));
        QCOMPARE(r.request("form@song", 0, 5).error().code, std::string("orch.auto.limit"));
        QCOMPARE(r.move("form@song", TaskState::Ready).error().code, std::string("orch.auto.limit"));
        auto u = r.autonomy->usage(r.sid).take();
        QCOMPARE(u.requests, std::int64_t{3});
        QCOMPARE(u.stopped, AutonomyStop::Calls);
        // One stop record, however often it was refused.
        int stops = 0;
        const auto events = r.store.read().take()->eventsFor(r.sid.str()).take();
        for (const auto& e : events)
            if (e.kind == kAutoStoppedEvent) ++stops;
        QCOMPARE(stops, 1);
        // Reopened services see the same counters and the same stop.
        SessionService sessions2(r.store, r.ids);
        ws::RequestJournal journal2(r.store, r.ids);
        auto song2 = ws::WorkspaceService::open(r.store, r.ids).take();
        AutonomousMode again(song2, sessions2, journal2, r.ids);
        QCOMPARE(again.admit(r.sid, 0).error().code, std::string("orch.auto.limit"));
        // A new start with higher limits continues.
        QVERIFY(r.autonomy->start(r.sid, {5, 3600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "more").ok());
        QVERIFY(r.request("form@song", 0, 6).ok());
        QCOMPARE(r.autonomy->usage(r.sid).take().requests, std::int64_t{4});
        QVERIFY(r.request("form@song", 0, 7).ok());
        QCOMPARE(r.request("form@song", 0, 8).error().code, std::string("orch.auto.limit"));  // 5 of 5
        int perVersion[3] = {0, 0, 0};
        const auto laterEvents = r.store.read().take()->eventsFor(r.sid.str()).take();
        for (const auto& e : laterEvents)
            if (e.kind == kAutoStoppedEvent) ++perVersion[Json::parse(e.payload).take()["version"].asInt()];
        QCOMPARE(perVersion[1], 1);
        QCOMPARE(perVersion[2], 1);
    }

    void pausedSessionAdmitsNothing() {
        Rig r;
        QVERIFY(r.autonomy->start(r.sid, {10, 3600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "").ok());
        QVERIFY(r.sessions->pause(r.sid, TaskActor::user()).ok());
        QCOMPARE(r.autonomy->admit(r.sid, 0).error().code, std::string("orch.session.paused"));
        QVERIFY(r.sessions->resume(r.sid, TaskActor::user()).ok());
        QVERIFY(r.autonomy->admit(r.sid, 0).ok());
    }

    void timeLimitUsesThePersistedStart() {
        Rig r;
        QVERIFY(r.autonomy->start(r.sid, {100, 60, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "").ok());
        r.advance(30);
        QVERIFY(r.request("form@song", 0, 1).ok());
        r.advance(31);
        auto late = r.request("form@song", 0, 2);
        QCOMPARE(late.error().code, std::string("orch.auto.limit"));
        QCOMPARE(r.autonomy->usage(r.sid).take().stopped, AutonomyStop::Time);
        // A restart with new limits keeps the original clock unless asked.
        QVERIFY(r.autonomy->start(r.sid, {100, 120, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "").ok());
        QCOMPARE(r.autonomy->usage(r.sid).take().elapsedSeconds, std::int64_t{61});
        QVERIFY(r.autonomy->start(r.sid, {100, 60, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "", true).ok());
        QCOMPARE(r.autonomy->usage(r.sid).take().elapsedSeconds, std::int64_t{0});
    }

    void costLimitCountsReservations() {
        Rig r;
        QVERIFY(r.autonomy->start(r.sid, {100, 3600, 1000}, AcceptancePolicy::StageValid, TaskActor::user(), "").ok());
        QVERIFY(r.request("form@song", 600, 1).ok());
        auto over = r.request("form@song", 500, 2);  // 600 reserved (unknown outcome) + 500 > 1000
        QCOMPARE(over.error().code, std::string("orch.auto.limit"));
        QCOMPARE(r.autonomy->usage(r.sid).take().stopped, AutonomyStop::Cost);
        QCOMPARE(r.autonomy->usage(r.sid).take().countedMicros, std::int64_t{600});
    }

    void stagesValidResultsWithCheckpointsMainUnchanged() {
        Rig r;
        QVERIFY(r.autonomy->start(r.sid, {100, 3600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "").ok());
        const auto mainBefore = r.token("main");
        for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
            QVERIFY(r.move(k, TaskState::Ready).ok());
            QVERIFY(r.move(k, TaskState::Running).ok());
            QVERIFY(r.move(k, TaskState::Succeeded).ok());
        }
        int pitch = 43;
        for (const char* k : {"bass@s01", "bass@s02", "bass@s03"}) {
            QVERIFY(r.move(k, TaskState::Ready).ok());
            QVERIFY(r.move(k, TaskState::Running).ok());
            auto c = mgtest::produceCandidate(*r.song, *r.sessions, r.sid, k, "draft-auto", pitch++).take();
            auto s = r.autonomy->stage(r.sid, c.recordHash);
            QVERIFY2(s.ok(), s.ok() ? "" : s.error().message.c_str());
            QVERIFY(s.value().outcome == StagingOutcome::Staged);
            auto cp = r.song->latestCheckpoint("draft-auto").take();
            QVERIFY(cp.has_value());
            QCOMPARE(cp->record.revision, *s.value().revision);
        }
        QCOMPARE(r.token("main"), mainBefore);
        QCOMPARE(r.autonomy->status(r.sid).take().staged.size(), std::size_t{3});
        QCOMPARE(r.autonomy->promote(r.sid, *r.mainPerson, TaskActor::agent("lead_composer"), "").error().code,
                 std::string("orch.auto.not_permitted"));
        QCOMPARE(r.token("main"), mainBefore);
        auto p = r.autonomy->promote(r.sid, *r.mainPerson, TaskActor::user(), "take the draft");
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().message.c_str());
        QCOMPARE(r.song->snapshot("main").take().revision.envelopeHash, r.song->snapshot("draft-auto").take().revision.envelopeHash);
    }

    void lockedMaterialIsHeld() {
        Rig r;
        QVERIFY(r.autonomy->start(r.sid, {100, 3600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "").ok());
        for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
            QVERIFY(r.move(k, TaskState::Ready).ok());
            QVERIFY(r.move(k, TaskState::Running).ok());
            QVERIFY(r.move(k, TaskState::Succeeded).ok());
        }
        QVERIFY(r.move("bass@s01", TaskState::Ready).ok());
        QVERIFY(r.move("bass@s01", TaskState::Running).ok());
        auto c = mgtest::produceCandidate(*r.song, *r.sessions, r.sid, "bass@s01", "draft-auto").take();
        // The person locks the Bass track on the draft after the candidate was made.
        auto locked = r.draftPerson->score();
        locked.tracks[0].locked = true;
        QVERIFY(r.draftPerson->edit(locked, "lock the bass").ok());
        const auto draft = r.token("draft-auto");
        auto s = r.autonomy->stage(r.sid, c.recordHash);
        QVERIFY(s.ok());
        QVERIFY(s.value().outcome == StagingOutcome::Held);
        QCOMPARE(r.token("draft-auto"), draft);
        QVERIFY(r.song->snapshot("draft-auto").take().envelope.score.tracks[0].locked);
        // A new result against the locked draft never becomes a candidate (MG-362 lock invariant).
        QVERIFY(!mgtest::produceCandidate(*r.song, *r.sessions, r.sid, "bass@s01", "draft-auto", 47).ok());
    }

    void holdAllHoldsEverything() {
        Rig r;
        QVERIFY(r.autonomy->start(r.sid, {100, 3600, 0}, AcceptancePolicy::HoldAll, TaskActor::user(), "").ok());
        for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
            QVERIFY(r.move(k, TaskState::Ready).ok());
            QVERIFY(r.move(k, TaskState::Running).ok());
            QVERIFY(r.move(k, TaskState::Succeeded).ok());
        }
        QVERIFY(r.move("bass@s01", TaskState::Ready).ok());
        QVERIFY(r.move("bass@s01", TaskState::Running).ok());
        auto c = mgtest::produceCandidate(*r.song, *r.sessions, r.sid, "bass@s01", "draft-auto").take();
        const auto draft = r.token("draft-auto");
        auto s = r.autonomy->stage(r.sid, c.recordHash).take();
        QVERIFY(s.outcome == StagingOutcome::Held);
        QCOMPARE(s.cause, std::string("policy_hold_all"));
        QCOMPARE(r.token("draft-auto"), draft);
        auto d = r.autonomy->decidePatch(r.sid, *r.draftPerson, c.recordHash, DecisionChoice::Approve, TaskActor::user(), "fine");
        QVERIFY2(d.ok(), d.ok() ? "" : d.error().message.c_str());
        QCOMPARE(r.song->snapshot("draft-auto").take().revision.envelopeHash, c.record.candidateHash);
    }
};

MG_QTEST_GUILESS_MAIN(test_autonomous_mode, TestAutonomousMode)
#include "test_autonomous_mode.moc"
