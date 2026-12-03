// MG-359 orchestration sessions on the in-memory reference store: create/load equality, atomic and stale-safe task
// moves, stage/mode/status rules, crash recovery (interrupted / uncertain) without any provider, corrupt history and
// failed commits. Qt-free contract in mg_core; QtTest is only the harness.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <set>

#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::orch;

namespace {
struct Fixture {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> workspace;
    Fixture() {
        workspace.emplace(ws::WorkspaceService::create(store, "session test", ids).value());
        QVERIFY(workspace->createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    }
};
TaskGraph plan3() { return planSongDag({{"intro", 1, 4}, {"verse", 5, 12}, {"chorus", 13, 20}}).value(); }
DurableSessionConfig config(ws::SessionMode mode = ws::SessionMode::Collaborative, std::string branch = "draft-1") {
    DurableSessionConfig c;
    c.mode = mode;
    c.branch = std::move(branch);
    c.brief = "A bright pop song in G major, about 100 bpm, with a hopeful chorus.";
    c.checkpointSeconds = 10;
    c.maxRevisionRounds = 2;
    c.seed = 42;
    return c;
}
// Moves one task from its current state, using the stored state and count.
Status move(SessionService& svc, const ws::SessionId& sid, const std::string& key, TaskState to, const TaskActor& a, std::string reason = "test") {
    auto v = svc.load(sid);
    if (!v.ok()) return v.error();
    const auto* t = v.value().task(key);
    if (!t) return Status::fail("test.missing", key);
    auto r = svc.transition(t->record.id, t->state, t->transitionCount(), to, a, std::move(reason));
    if (!r.ok()) return r.error();
    return okStatus();
}
std::string fingerprint(const SessionView& v) {
    std::string s = std::string(ws::sessionModeName(v.record.mode)) + "|" + v.record.branch.str() + "|" + std::string(durableSessionStageName(v.stage)) + "|" +
                    std::string(ws::sessionStatusName(v.record.status)) + "|" + v.brief + "|" + std::to_string(v.checkpointSeconds) + "|" +
                    std::to_string(v.maxRevisionRounds) + "|" + std::to_string(v.seed) + "|" + v.graph.toJson().dump();
    for (const auto& t : v.tasks) {
        s += "\n" + t.record.id.str() + " " + t.key + " " + std::to_string(t.queue) + " " + std::string(taskStateName(t.state)) + " " +
             t.record.role + " " + t.record.baseRevision.str() + " " + std::string(ws::taskStatusName(t.record.status)) + " " + (t.dispatchIntent ? "D" : "-");
        for (const auto& h : t.history) s += " " + taskTransitionToJson(h).dump();
    }
    return s;
}
}  // namespace

class TestSessionService : public QObject {
    Q_OBJECT
private slots:
    void stageNames() {
        for (auto s : {DurableSessionStage::Plan, DurableSessionStage::Foundation, DurableSessionStage::Sections, DurableSessionStage::Arrangement, DurableSessionStage::Review,
                       DurableSessionStage::Approval, DurableSessionStage::Done})
            QCOMPARE(durableSessionStageFromName(durableSessionStageName(s)), std::optional<DurableSessionStage>(s));
        QVERIFY(!durableSessionStageFromName("mixing"));
    }

    // US1 / SC-001: create then load is equal on every field.
    void createAndLoad() {
        Fixture f;
        SessionService svc(f.store, f.ids);
        auto created = svc.create(config(), plan3(), TaskActor::user());
        QVERIFY2(created.ok(), created.ok() ? "" : created.error().message.c_str());
        const auto& v = created.value();
        QCOMPARE(v.tasks.size(), std::size_t{16});
        QCOMPARE(v.stage, DurableSessionStage::Plan);
        QCOMPARE(v.record.status, ws::SessionStatus::Active);
        QCOMPARE(v.record.mode, ws::SessionMode::Collaborative);
        QVERIFY(v.record.briefHash.has_value());
        const auto head = f.workspace->snapshot("draft-1").value().revision.id;
        for (std::size_t i = 0; i < v.tasks.size(); ++i) {
            QCOMPARE(v.tasks[i].queue, static_cast<int>(i));
            QCOMPARE(v.tasks[i].state, TaskState::Queued);
            QCOMPARE(v.tasks[i].record.baseRevision, head);
            QCOMPARE(v.tasks[i].record.providerProfile, std::string("offline"));
            QCOMPARE(v.tasks[i].record.role, std::string(roleForTaskKind(v.tasks[i].kind)));
        }
        QCOMPARE(v.tasks.front().key, std::string("form@song"));
        QCOMPARE(v.tasks.back().key, std::string("review@song"));
        auto loaded = svc.load(v.record.id);
        QVERIFY(loaded.ok());
        QCOMPARE(fingerprint(loaded.value()), fingerprint(v));
        const auto plan = plan3();
        for (const auto& pt : plan.tasks()) {
            const auto* lt = loaded.value().graph.find(pt.key);
            QVERIFY(lt != nullptr);
            QCOMPARE(std::set<std::string>(lt->prerequisites.begin(), lt->prerequisites.end()),
                     std::set<std::string>(pt.prerequisites.begin(), pt.prerequisites.end()));
            QCOMPARE(lt->region, pt.region);
            QCOMPARE(lt->kind, pt.kind);
        }
        QCOMPARE(loaded.value().graph.tasks().size(), plan.tasks().size());
        auto all = svc.list();
        QVERIFY(all.ok());
        QCOMPARE(all.value().size(), std::size_t{1});

        // Several moves, then reload equality and exact states (ready is not lost).
        const auto sid = v.record.id;
        QVERIFY(move(svc, sid, "form@song", TaskState::Ready, TaskActor::systemActor()).ok());
        QVERIFY(move(svc, sid, "form@song", TaskState::Running, TaskActor::agent("form_specialist")).ok());
        QVERIFY(move(svc, sid, "form@song", TaskState::WaitingApproval, TaskActor::agent("form_specialist")).ok());
        QVERIFY(move(svc, sid, "form@song", TaskState::Succeeded, TaskActor::user(), "approved").ok());
        QVERIFY(move(svc, sid, "harmony@song", TaskState::Ready, TaskActor::systemActor()).ok());
        auto after = svc.load(sid).value();
        QCOMPARE(after.task("form@song")->state, TaskState::Succeeded);
        QCOMPARE(after.task("form@song")->record.status, ws::TaskStatus::Approved);
        QCOMPARE(after.task("form@song")->history.size(), std::size_t{4});
        QCOMPARE(after.task("harmony@song")->state, TaskState::Ready);
        QCOMPARE(after.task("harmony@song")->record.status, ws::TaskStatus::Queued);
        QCOMPARE(fingerprint(svc.load(sid).value()), fingerprint(after));
    }

    void createRefusals() {
        Fixture f;
        SessionService svc(f.store, f.ids);
        QCOMPARE(svc.create(config(ws::SessionMode::Collaborative, "nope"), plan3(), TaskActor::user()).error().code, std::string("orch.session.branch"));
        QCOMPARE(svc.create(config(ws::SessionMode::Autonomous, "main"), plan3(), TaskActor::user()).error().code, std::string("orch.session.branch"));
        QVERIFY(svc.create(config(ws::SessionMode::Guided, "main"), plan3(), TaskActor::user()).ok());
        auto big = config();
        big.brief = std::string(kMaxBriefBytes + 1, 'x');
        QCOMPARE(svc.create(big, plan3(), TaskActor::user()).error().code, std::string("orch.session.config"));
        auto badSeconds = config();
        badSeconds.checkpointSeconds = 0;
        QCOMPARE(svc.create(badSeconds, plan3(), TaskActor::user()).error().code, std::string("orch.session.config"));
        auto badRounds = config();
        badRounds.maxRevisionRounds = 11;
        QCOMPARE(svc.create(badRounds, plan3(), TaskActor::user()).error().code, std::string("orch.session.config"));
        QCOMPARE(svc.create(config(), plan3(), TaskActor::agent("coordinator")).error().code, std::string("orch.session.actor"));
        QVERIFY(svc.create(config(), TaskGraph{}, TaskActor::systemActor()).ok());  // zero tasks allowed
        auto noBrief = config();
        noBrief.brief.clear();
        auto nb = svc.create(noBrief, plan3(), TaskActor::user());
        QVERIFY(nb.ok());
        QVERIFY(!nb.value().record.briefHash.has_value());
        QCOMPARE(svc.load(ws::SessionId(f.ids.nextUuid().value())).error().code, std::string("orch.session.not_found"));
    }

    // US3: stale, illegal, failed commit.
    void atomicAndStale() {
        Fixture f;
        SessionService svc(f.store, f.ids);
        const auto sid = svc.create(config(), plan3(), TaskActor::user()).value().record.id;
        auto v = svc.load(sid).value();
        const auto form = v.task("form@song")->record.id;
        QVERIFY(svc.transition(form, TaskState::Queued, 0, TaskState::Ready, TaskActor::systemActor(), "deps met").ok());
        // Stale: same expectation again.
        QCOMPARE(svc.transition(form, TaskState::Queued, 0, TaskState::Ready, TaskActor::systemActor(), "again").error().code, std::string("orch.session.stale"));
        QCOMPARE(svc.transition(form, TaskState::Ready, 0, TaskState::Running, TaskActor::systemActor(), "count stale").error().code,
                 std::string("orch.session.stale"));
        // Illegal pair and actor (MG-357) store nothing.
        QCOMPARE(svc.transition(form, TaskState::Ready, 1, TaskState::Succeeded, TaskActor::user(), "").error().code, std::string("orch.task.transition"));
        QVERIFY(svc.transition(form, TaskState::Ready, 1, TaskState::Running, TaskActor::systemActor(), "").ok());
        QVERIFY(svc.transition(form, TaskState::Running, 2, TaskState::WaitingApproval, TaskActor::systemActor(), "").ok());
        QCOMPARE(svc.transition(form, TaskState::WaitingApproval, 3, TaskState::Succeeded, TaskActor::agent("reviewer"), "").error().code,
                 std::string("orch.task.actor"));
        // Failed commit: nothing visible.
        const std::string before = fingerprint(svc.load(sid).value());
        f.store.failNextCommitForTest();
        QVERIFY(!svc.transition(form, TaskState::WaitingApproval, 3, TaskState::Succeeded, TaskActor::user(), "approve").ok());
        QCOMPARE(fingerprint(svc.load(sid).value()), before);
        QVERIFY(svc.transition(form, TaskState::WaitingApproval, 3, TaskState::Succeeded, TaskActor::user(), "approve").ok());
        QCOMPARE(svc.transition(ws::TaskId(f.ids.nextUuid().value()), TaskState::Queued, 0, TaskState::Ready, TaskActor::systemActor(), "").error().code,
                 std::string("orch.session.not_found"));
        // Read-only store refuses writes.
        f.store.setReadOnly(true);
        QVERIFY(!svc.setStage(sid, DurableSessionStage::Foundation, TaskActor::systemActor()).ok());
        f.store.setReadOnly(false);
    }

    void stageModeStatus() {
        Fixture f;
        SessionService svc(f.store, f.ids);
        const auto sid = svc.create(config(), plan3(), TaskActor::user()).value().record.id;
        // Stage: system one step forward only; user any.
        QVERIFY(svc.setStage(sid, DurableSessionStage::Foundation, TaskActor::systemActor()).ok());
        QCOMPARE(svc.setStage(sid, DurableSessionStage::Review, TaskActor::systemActor()).error().code, std::string("orch.session.stage"));
        QCOMPARE(svc.setStage(sid, DurableSessionStage::Plan, TaskActor::systemActor()).error().code, std::string("orch.session.stage"));
        QCOMPARE(svc.setStage(sid, DurableSessionStage::Sections, TaskActor::agent("coordinator")).error().code, std::string("orch.session.actor"));
        QVERIFY(svc.setStage(sid, DurableSessionStage::Review, TaskActor::user()).ok());
        QVERIFY(svc.setStage(sid, DurableSessionStage::Plan, TaskActor::user()).ok());
        QCOMPARE(svc.load(sid).value().stage, DurableSessionStage::Plan);
        // Mode: user only; main branch requires guided (draft target here, so any mode).
        QCOMPARE(svc.setMode(sid, ws::SessionMode::Autonomous, TaskActor::systemActor()).error().code, std::string("orch.session.actor"));
        QVERIFY(svc.setMode(sid, ws::SessionMode::Autonomous, TaskActor::user()).ok());
        QCOMPARE(svc.load(sid).value().record.mode, ws::SessionMode::Autonomous);
        const auto guided = svc.create(config(ws::SessionMode::Guided, "main"), plan3(), TaskActor::user()).value().record.id;
        QCOMPARE(svc.setMode(guided, ws::SessionMode::Autonomous, TaskActor::user()).error().code, std::string("orch.session.branch"));
        // Pause/resume: user only.
        QCOMPARE(svc.pause(sid, TaskActor::systemActor()).error().code, std::string("orch.session.actor"));
        QVERIFY(svc.pause(sid, TaskActor::user()).ok());
        QCOMPARE(svc.load(sid).value().record.status, ws::SessionStatus::Paused);
        // Paused: system/agent task moves refused, user moves and cancels allowed.
        QCOMPARE(move(svc, sid, "form@song", TaskState::Ready, TaskActor::systemActor()).error().code, std::string("orch.session.paused"));
        QCOMPARE(svc.resume(sid, TaskActor::systemActor()).error().code, std::string("orch.session.actor"));
        QVERIFY(svc.resume(sid, TaskActor::user()).ok());
        QVERIFY(move(svc, sid, "form@song", TaskState::Ready, TaskActor::systemActor()).ok());
        // Complete requires every task final.
        QCOMPARE(svc.complete(sid, TaskActor::user()).error().code, std::string("orch.session.incomplete"));
        // Cancel cancels every non-final task in the same write.
        QVERIFY(svc.cancel(sid, TaskActor::user(), "stop").ok());
        auto cancelled = svc.load(sid).value();
        QCOMPARE(cancelled.record.status, ws::SessionStatus::Cancelled);
        for (const auto& t : cancelled.tasks) QCOMPARE(t.state, TaskState::Cancelled);
        QCOMPARE(move(svc, sid, "harmony@song", TaskState::Ready, TaskActor::user()).error().code, std::string("orch.session.closed"));
        QCOMPARE(svc.setStage(sid, DurableSessionStage::Done, TaskActor::user()).error().code, std::string("orch.session.closed"));
        QCOMPARE(svc.cancel(sid, TaskActor::user(), "again").error().code, std::string("orch.session.closed"));
        // A session whose tasks are all final completes.
        const auto empty = svc.create(config(), TaskGraph{}, TaskActor::user()).value().record.id;
        QVERIFY(svc.complete(empty, TaskActor::systemActor()).ok());
        QCOMPARE(svc.load(empty).value().record.status, ws::SessionStatus::Completed);
    }

    // US2 / SC-002: crash recovery without a provider; idempotent; user-only resume.
    void crashRecovery() {
        Fixture f;
        ws::SessionId sid;
        {
            SessionService svc(f.store, f.ids);
            const auto id = svc.create(config(), plan3(), TaskActor::user()).value().record.id;
            sid = id;
            for (const char* k : {"form@song"}) {
                QVERIFY(move(svc, id, k, TaskState::Ready, TaskActor::systemActor()).ok());
                QVERIFY(move(svc, id, k, TaskState::Running, TaskActor::systemActor()).ok());
                QVERIFY(move(svc, id, k, TaskState::Succeeded, TaskActor::systemActor()).ok());
            }
            for (const char* k : {"harmony@song", "rhythm@s01"}) {
                QVERIFY(move(svc, id, k, TaskState::Ready, TaskActor::systemActor()).ok());
                QVERIFY(move(svc, id, k, TaskState::Running, TaskActor::systemActor()).ok());
            }
            auto v = svc.load(id).value();
            // Dispatch intent only for harmony; refused for a task that is not running.
            QVERIFY(svc.markDispatchIntent(v.task("harmony@song")->record.id, v.task("harmony@song")->transitionCount()).ok());
            QCOMPARE(svc.markDispatchIntent(v.task("motif@song")->record.id, 0).error().code, std::string("orch.session.dispatch"));
            QCOMPARE(svc.markDispatchIntent(v.task("rhythm@s01")->record.id, 0).error().code, std::string("orch.session.stale"));
            QVERIFY(svc.load(id).value().task("harmony@song")->dispatchIntent);
        }  // the service is dropped without any shutdown: a "crash"
        SessionService reopened(f.store, f.ids);
        auto loaded = reopened.load(sid).value();  // loading is read-only
        QCOMPARE(loaded.task("harmony@song")->state, TaskState::Running);
        auto report = reopened.recoverAfterRestart(sid);
        QVERIFY(report.ok());
        QCOMPARE(report.value().moved.size(), std::size_t{2});
        QVERIFY(report.value().sessionInterrupted);
        auto v = reopened.load(sid).value();
        QCOMPARE(v.task("harmony@song")->state, TaskState::Uncertain);
        QCOMPARE(v.task("rhythm@s01")->state, TaskState::Interrupted);
        QCOMPARE(v.task("form@song")->state, TaskState::Succeeded);
        QCOMPARE(v.task("harmony@song")->history.back().actor, std::string("system"));
        QVERIFY(v.task("harmony@song")->history.back().reason.find("restart") != std::string::npos);
        QVERIFY(!v.task("harmony@song")->dispatchIntent);
        QCOMPARE(v.record.status, ws::SessionStatus::Interrupted);
        // Idempotent.
        const std::string before = fingerprint(v);
        auto again = reopened.recoverAfterRestart(sid);
        QVERIFY(again.ok());
        QVERIFY(again.value().moved.empty());
        QCOMPARE(fingerprint(reopened.load(sid).value()), before);
        // Only the user resumes; retries of uncertain are user-only (MG-357).
        QCOMPARE(reopened.resume(sid, TaskActor::systemActor()).error().code, std::string("orch.session.actor"));
        QVERIFY(reopened.resume(sid, TaskActor::user()).ok());
        QCOMPARE(move(reopened, sid, "harmony@song", TaskState::Queued, TaskActor::systemActor()).error().code, std::string("orch.task.actor"));
        QVERIFY(move(reopened, sid, "harmony@song", TaskState::Queued, TaskActor::user(), "retry authorized").ok());
    }

    // Convergence T017/T018: read-only recovery is reported, not stored; the system may cancel a task while paused.
    void readOnlyRecoveryAndPausedCancel() {
        Fixture f;
        SessionService svc(f.store, f.ids);
        const auto sid = svc.create(config(), plan3(), TaskActor::user()).value().record.id;
        QVERIFY(move(svc, sid, "form@song", TaskState::Ready, TaskActor::systemActor()).ok());
        QVERIFY(move(svc, sid, "form@song", TaskState::Running, TaskActor::systemActor()).ok());
        const std::string before = fingerprint(svc.load(sid).value());
        f.store.setReadOnly(true);
        auto report = svc.recoverAfterRestart(sid);
        QVERIFY(report.ok());
        QVERIFY(!report.value().stored);
        QCOMPARE(report.value().moved.size(), std::size_t{1});
        QCOMPARE(report.value().moved.front().second, TaskState::Interrupted);
        QVERIFY(report.value().sessionInterrupted);
        QCOMPARE(fingerprint(svc.load(sid).value()), before);
        f.store.setReadOnly(false);
        QVERIFY(svc.recoverAfterRestart(sid).value().stored);
        // Interrupted session: system task moves are refused except cancel.
        QCOMPARE(move(svc, sid, "harmony@song", TaskState::Ready, TaskActor::systemActor()).error().code, std::string("orch.session.paused"));
        QVERIFY(move(svc, sid, "harmony@song", TaskState::Cancelled, TaskActor::systemActor()).ok());
        QCOMPARE(move(svc, sid, "motif@song", TaskState::Cancelled, TaskActor::agent("melody_specialist")).error().code, std::string("orch.session.paused"));
    }

    void corruptHistoryDetected() {
        Fixture f;
        SessionService svc(f.store, f.ids);
        const auto sid = svc.create(config(), plan3(), TaskActor::user()).value().record.id;
        QVERIFY(move(svc, sid, "form@song", TaskState::Ready, TaskActor::systemActor()).ok());
        // Tamper: a coarse status that the history does not produce.
        auto txr = f.store.write();
        auto& tx = txr.value();
        auto tasks = tx->tasks(sid).value();
        auto rec = tasks.front();
        rec.status = ws::TaskStatus::Approved;
        QVERIFY(tx->updateTask(rec).ok());
        QVERIFY(tx->commit().ok());
        auto r = svc.load(sid);
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string("orch.session.corrupt"));
    }
};

MG_QTEST_APPLESS_MAIN(test_session_service, TestSessionService)
#include "test_session_service.moc"
