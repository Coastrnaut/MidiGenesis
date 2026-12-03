// MG-370 pause and resume on the in-memory reference store: a pause starts nothing new, cancels pending jobs (ready
// tasks requeued, never-sent requests abandoned), lets running tasks finish and then pauses with a checkpoint; resume
// keeps completed tasks unchanged, requeues interrupted ones and never resends requests whose outcome is unknown.
// Scripted fixtures only; nothing is sent to any provider.
#include "mg_test_main.h"
#include <QtTest>

#include <optional>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/pause_resume.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::orch;

namespace {
std::string digest(int n) {
    std::string s(64, 'a');
    s[63] = static_cast<char>('0' + (n % 10));
    return s;
}

struct Rig {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<ws::RequestJournal> journal;
    std::optional<PauseControl> pause;
    ws::SessionId sid;
    Rig() {
        song.emplace(ws::WorkspaceService::create(store, "pause", ids).take());
        auto person = ws::DocumentBridge::attach(*song).take();
        if (!person.edit(mgtest::modeSong(), "seed").ok()) qFatal("seed failed");
        if (!song->createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) qFatal("branch failed");
        sessions.emplace(store, ids, mgtest::StepClock{});
        journal.emplace(store, ids, mgtest::StepClock{});
        pause.emplace(*song, *sessions, *journal, ids, mgtest::StepClock{});
        sid = mgtest::createModeSession(*sessions, ws::SessionMode::Collaborative, "draft-1").take();
    }
    mgtest::Mover gated() {
        return [this](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = pause->transition(t, from, n, to, a, "pause test");
            if (!r.ok()) return r.error();
            return okStatus();
        };
    }
    Status move(const std::string& key, TaskState to, const TaskActor& a = TaskActor::systemActor()) {
        return mgtest::moveTask(*sessions, sid, key, to, a, gated());
    }
    TaskState state(const std::string& key) { return sessions->load(sid).value().task(key)->state; }
    ws::TaskId id(const std::string& key) { return mgtest::taskId(*sessions, sid, key); }
    ws::AttemptId intent(const std::string& key, int n) {
        return journal->recordIntent(ws::IntentInput{id(key), 100, true, digest(n), std::nullopt, std::nullopt, std::nullopt}).take().attempt;
    }
    std::size_t attempts() { return store.read().take()->attemptsForSession(sid).take().size(); }
    std::string history(const std::string& key) {
        std::string s;
        const auto view = sessions->load(sid).take();
        for (const auto& h : view.task(key)->history) s += taskTransitionToJson(h).dump();
        return s;
    }
};
}  // namespace

class TestPauseResume : public QObject {
    Q_OBJECT
private slots:
    void pauseWaitsForRunningTasksAndCancelsPendingJobs() {
        Rig r;
        QVERIFY(r.move("form@song", TaskState::Ready).ok());
        QVERIFY(r.move("form@song", TaskState::Running).ok());
        QVERIFY(r.move("rhythm@s01", TaskState::Ready).ok());
        QVERIFY(r.move("rhythm@s01", TaskState::Running).ok());
        QVERIFY(r.move("rhythm@s02", TaskState::Ready).ok());  // ready, not started
        const auto neverSent = r.intent("rhythm@s01", 1);         // recorded, never dispatched
        QCOMPARE(r.pause->requestPause(r.sid, TaskActor::systemActor(), "").error().code, std::string("orch.pause.not_permitted"));
        auto req = r.pause->requestPause(r.sid, TaskActor::user(), "lunch");
        QVERIFY2(req.ok(), req.ok() ? "" : req.error().message.c_str());
        QCOMPARE(req.value().requeued.size(), std::size_t{1});
        QCOMPARE(req.value().abandoned.size(), std::size_t{1});
        QCOMPARE(req.value().abandoned.front(), neverSent);
        QCOMPARE(req.value().state.phase, PausePhase::Pausing);
        QCOMPARE(req.value().state.runningTasks, std::size_t{2});
        QCOMPARE(r.state("rhythm@s02"), TaskState::Queued);
        auto attempt = r.store.read().take()->attempt(neverSent).take();
        QCOMPARE(attempt->state, ws::DispatchState::Cancelled);
        // Nothing new starts; no request is admitted.
        QCOMPARE(r.move("rhythm@s02", TaskState::Ready).error().code, std::string("orch.pause.pending"));
        QCOMPARE(r.pause->admit(r.sid).error().code, std::string("orch.pause.pending"));
        QCOMPARE(r.pause->requestPause(r.sid, TaskActor::user(), "").error().code, std::string("orch.pause.pending"));
        // Running tasks finish their atomic step.
        QVERIFY(r.move("form@song", TaskState::Succeeded).ok());
        QCOMPARE(r.pause->state(r.sid).take().phase, PausePhase::Pausing);
        QVERIFY(r.move("rhythm@s01", TaskState::WaitingApproval, TaskActor::agent("rhythm_specialist")).ok());
        auto st = r.pause->state(r.sid).take();
        QCOMPARE(st.phase, PausePhase::Paused);
        QCOMPARE(r.sessions->load(r.sid).value().record.status, ws::SessionStatus::Paused);
        auto cp = r.song->latestCheckpoint("draft-1").take();
        QVERIFY(cp.has_value());
        QCOMPARE(cp->record.reason, ws::CheckpointReason::Stage);
    }

    void pauseWithNothingRunningIsImmediate() {
        Rig r;
        auto req = r.pause->requestPause(r.sid, TaskActor::user(), "");
        QVERIFY(req.ok());
        QCOMPARE(req.value().state.phase, PausePhase::Paused);
        QVERIFY(req.value().state.checkpoint.has_value());
        QCOMPARE(r.pause->requestPause(r.sid, TaskActor::user(), "").error().code, std::string("orch.pause.paused"));
    }

    void resumeNeverRegeneratesOrResends() {
        Rig r;
        // form completed; rhythm@s01 running with a dispatched request (outcome unknown after the crash); rhythm@s02
        // running without dispatch (interrupted after the crash).
        QVERIFY(r.move("form@song", TaskState::Ready).ok());
        QVERIFY(r.move("form@song", TaskState::Running).ok());
        QVERIFY(r.move("form@song", TaskState::Succeeded).ok());
        QVERIFY(r.move("rhythm@s01", TaskState::Ready).ok());
        QVERIFY(r.move("rhythm@s01", TaskState::Running).ok());
        {
            auto v = r.sessions->load(r.sid).take();
            QVERIFY(r.sessions->markDispatchIntent(v.task("rhythm@s01")->record.id, v.task("rhythm@s01")->transitionCount()).ok());
        }
        const auto sent = r.intent("rhythm@s01", 2);
        QVERIFY(r.journal->beginDispatch(sent).ok());
        QVERIFY(r.move("rhythm@s02", TaskState::Ready).ok());
        QVERIFY(r.move("rhythm@s02", TaskState::Running).ok());
        const auto formHistory = r.history("form@song");
        // Crash: recovery marks the tasks and the session; the journal marks the dispatched request uncertain.
        QVERIFY(r.sessions->recoverAfterRestart(r.sid).ok());
        QVERIFY(r.journal->recover().ok());
        QCOMPARE(r.state("rhythm@s01"), TaskState::Uncertain);
        QCOMPARE(r.state("rhythm@s02"), TaskState::Interrupted);
        const auto before = r.attempts();

        auto plan = r.pause->resumePlan(r.sid).take();
        QCOMPARE(plan.completed, std::vector<std::string>{"form@song"});
        QCOMPARE(plan.interrupted, std::vector<std::string>{"rhythm@s02"});
        QCOMPARE(plan.uncertain, std::vector<std::string>{"rhythm@s01"});
        QCOMPARE(plan.pendingDecisions.size(), std::size_t{1});
        QCOMPARE(r.pause->resume(r.sid, TaskActor::systemActor()).error().code, std::string("orch.pause.not_permitted"));

        auto rep = r.pause->resume(r.sid, TaskActor::user());
        QVERIFY2(rep.ok(), rep.ok() ? "" : rep.error().message.c_str());
        QCOMPARE(rep.value().requeued.size(), std::size_t{1});
        QCOMPARE(rep.value().kept, std::size_t{1});
        QCOMPARE(rep.value().untouched, std::vector<std::string>{"rhythm@s01"});
        QCOMPARE(rep.value().pendingRequests, std::vector<ws::AttemptId>{sent});
        QCOMPARE(r.history("form@song"), formHistory);  // completed work untouched
        QCOMPARE(r.state("rhythm@s02"), TaskState::Queued);
        QCOMPARE(r.state("rhythm@s01"), TaskState::Uncertain);
        QCOMPARE(r.attempts(), before);  // nothing resent
        QCOMPARE(r.sessions->load(r.sid).value().record.status, ws::SessionStatus::Active);
        // The uncertain task's request is not admitted again until the person decides.
        QCOMPARE(r.pause->admitTask(r.id("rhythm@s01")).error().code, std::string("orch.pause.unknown_request"));
        QVERIFY(r.pause->admitTask(r.id("rhythm@s02")).ok());
        QCOMPARE(r.pause->resume(r.sid, TaskActor::user()).error().code, std::string("orch.pause.running"));
    }

    void journalResolutionKeepsTheSessionLoadable() {
        Rig r;
        QVERIFY(r.move("form@song", TaskState::Ready).ok());
        QVERIFY(r.move("form@song", TaskState::Running).ok());
        // With the option the task row is left to the session lifecycle: the session still loads.
        ws::ResolveOptions keep;
        keep.keepTaskStatus = true;
        auto first = r.journal->recordIntent(ws::IntentInput{r.id("form@song"), 100, true, digest(5), std::nullopt, std::nullopt, std::nullopt});
        QVERIFY2(first.ok(), first.ok() ? "" : first.error().message.c_str());
        auto kept = r.journal->resolve(first.value().attempt, ws::Resolution::Abandon, ws::Actor::user(), keep);
        QVERIFY2(kept.ok(), kept.ok() ? "" : kept.error().message.c_str());
        QVERIFY(r.sessions->load(r.sid).ok());
        QCOMPARE(r.state("form@song"), TaskState::Running);
        // Without the option the journal moves the orchestration task itself, through the MG-357 lifecycle (queued ->
        // cancelled by the user, with its task.transition event), so the session stays loadable either way.
        const auto rhythm = r.id("rhythm@s01");
        auto other = r.journal->recordIntent(ws::IntentInput{rhythm, 100, true, digest(6), std::nullopt, std::nullopt, std::nullopt});
        QVERIFY2(other.ok(), other.ok() ? "" : other.error().message.c_str());
        auto resolved = r.journal->resolve(other.value().attempt, ws::Resolution::Abandon, ws::Actor::user());
        QVERIFY2(resolved.ok(), resolved.ok() ? "" : resolved.error().message.c_str());
        auto row = r.store.read().take()->task(rhythm).take();
        QCOMPARE(row->status, ws::TaskStatus::Cancelled);
        QVERIFY(r.sessions->load(r.sid).ok());
        QCOMPARE(r.state("rhythm@s01"), TaskState::Cancelled);
    }

    void readOnlyWorkspaceRefusesPauseAndResume() {
        Rig r;
        r.store.setReadOnly(true);
        QCOMPARE(r.pause->requestPause(r.sid, TaskActor::user(), "").error().code, std::string("ws.service.read_only"));
        QCOMPARE(r.pause->resume(r.sid, TaskActor::user()).error().code, std::string("ws.service.read_only"));
        r.store.setReadOnly(false);
        QCOMPARE(r.pause->state(r.sid).take().phase, PausePhase::Running);
    }

    void resumeClearsAPendingPause() {
        Rig r;
        QVERIFY(r.move("form@song", TaskState::Ready).ok());
        QVERIFY(r.move("form@song", TaskState::Running).ok());
        QVERIFY(r.pause->requestPause(r.sid, TaskActor::user(), "").ok());
        QCOMPARE(r.pause->state(r.sid).take().phase, PausePhase::Pausing);
        QVERIFY(r.pause->resume(r.sid, TaskActor::user()).ok());
        QCOMPARE(r.pause->state(r.sid).take().phase, PausePhase::Running);
        QVERIFY(r.pause->admit(r.sid).ok());
    }
};

MG_QTEST_GUILESS_MAIN(test_pause_resume, TestPauseResume)
#include "test_pause_resume.moc"
