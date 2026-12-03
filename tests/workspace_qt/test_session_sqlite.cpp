// MG-359 acceptance on a real SQLite workspace file: a session (config, stage, queue, mode, branch target, states,
// dependencies, history) survives close and reopen exactly; a simulated crash with running tasks is recovered to
// interrupted / uncertain as recorded system transitions; nothing is ever sent to a provider (a scripted mock provider
// in scope records zero calls, and the session service has no provider parameter at all).
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

namespace {
std::string utf8(const QString& s) { return s.toUtf8().toStdString(); }
std::string fingerprint(const SessionView& v) {
    std::string s = std::string(sessionModeName(v.record.mode)) + "|" + v.record.branch.str() + "|" + std::string(durableSessionStageName(v.stage)) + "|" +
                    std::string(sessionStatusName(v.record.status)) + "|" + v.brief + "|" + std::to_string(v.checkpointSeconds) + "|" +
                    std::to_string(v.maxRevisionRounds) + "|" + std::to_string(v.seed) + "|" + v.graph.toJson().dump();
    for (const auto& t : v.tasks) {
        s += "\n" + t.record.id.str() + " " + t.key + " " + std::to_string(t.queue) + " " + std::string(taskStateName(t.state)) + " " +
             std::string(taskStatusName(t.record.status)) + " " + t.record.baseRevision.str() + (t.dispatchIntent ? " D" : " -");
        for (const auto& h : t.history) s += " " + taskTransitionToJson(h).dump();
    }
    return s;
}
Status move(SessionService& svc, const SessionId& sid, const std::string& key, TaskState to, const TaskActor& a) {
    auto v = svc.load(sid);
    if (!v.ok()) return v.error();
    const auto* t = v.value().task(key);
    auto r = svc.transition(t->record.id, t->state, t->transitionCount(), to, a, "sqlite test");
    if (!r.ok()) return r.error();
    return okStatus();
}
}  // namespace

class TestSessionSqlite : public QObject {
    Q_OBJECT
private slots:
    void restartReconstructsWithoutProviderCalls() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const std::string path = utf8(dir.filePath(QStringLiteral("workspace.sqlite")));
        ai::ScriptedModelProvider provider("never-called", ai::localCompatibleCapabilities(false), {});

        SessionId sid;
        std::string before;
        std::string assignmentHistory;
        {
            auto store = SqliteWorkspaceStore::open(path);
            QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
            auto wsvc = WorkspaceService::create(*store.value(), "Durable session");
            QVERIFY(wsvc.ok());
            QVERIFY(wsvc.value().createBranch("draft-1", BranchKind::Draft, "main", Actor::user()).ok());
            SessionService svc(*store.value());
            DurableSessionConfig cfg;
            cfg.mode = SessionMode::Collaborative;
            cfg.branch = "draft-1";
            cfg.brief = "Slow ballad in D minor with a modulation to F major in the bridge.";
            cfg.checkpointSeconds = 15;
            cfg.maxRevisionRounds = 3;
            cfg.seed = 7;
            auto created = svc.create(cfg, planSongDag({{"intro", 1, 4}, {"verse", 5, 12}, {"chorus", 13, 20}}).value(), TaskActor::user());
            QVERIFY2(created.ok(), created.ok() ? "" : created.error().message.c_str());
            sid = created.value().record.id;
            QVERIFY(svc.setStage(sid, DurableSessionStage::Foundation, TaskActor::systemActor()).ok());
            for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
                QVERIFY(move(svc, sid, k, TaskState::Ready, TaskActor::systemActor()).ok());
                QVERIFY(move(svc, sid, k, TaskState::Running, TaskActor::systemActor()).ok());
                QVERIFY(move(svc, sid, k, TaskState::WaitingApproval, TaskActor::systemActor()).ok());
                QVERIFY(move(svc, sid, k, TaskState::Succeeded, TaskActor::user()).ok());
            }
            QVERIFY(move(svc, sid, "bass@s01", TaskState::Ready, TaskActor::systemActor()).ok());
            QVERIFY(move(svc, sid, "bass@s01", TaskState::Running, TaskActor::agent("bass_specialist")).ok());
            QVERIFY(move(svc, sid, "bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
            QVERIFY(move(svc, sid, "rhythm@s01", TaskState::Ready, TaskActor::systemActor()).ok());
            QVERIFY(move(svc, sid, "rhythm@s01", TaskState::Running, TaskActor::systemActor()).ok());
            QVERIFY(move(svc, sid, "rhythm@s02", TaskState::Ready, TaskActor::systemActor()).ok());
            QVERIFY(move(svc, sid, "rhythm@s02", TaskState::Running, TaskActor::systemActor()).ok());
            auto v = svc.load(sid).value();
            QVERIFY(svc.markDispatchIntent(v.task("rhythm@s02")->record.id, v.task("rhythm@s02")->transitionCount()).ok());
            // MG-360: reassign a queued task (provider, scope, seed) before closing.
            AssignmentService assign(*store.value());
            auto next = svc.load(sid).value().task("bass@s02")->assignment;
            next.providerProfile = "pp_0123456789abcdef";
            next.scope.tracks = {"Bass"};
            next.seed = 11;
            QVERIFY(assign.reassign(svc.load(sid).value().task("bass@s02")->record.id, 1, next, TaskActor::user(), "local model").ok());
            assignmentHistory.clear();
            for (const auto& r : assign.history(svc.load(sid).value().task("bass@s02")->record.id).value())
                assignmentHistory += std::to_string(r.version) + r.actor + r.reason + assignmentToJson(r.assignment).dump() + ";";
            before = fingerprint(svc.load(sid).value());
            // The store is closed here without any orderly session shutdown (running tasks left running).
        }
        {
            auto store = SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            SessionService svc(*store.value());
            auto loaded = svc.load(sid);
            QVERIFY2(loaded.ok(), loaded.ok() ? "" : loaded.error().message.c_str());
            QCOMPARE(fingerprint(loaded.value()), before);  // exact reconstruction, nothing changed by loading
            const auto& v = loaded.value();
            QCOMPARE(v.stage, DurableSessionStage::Foundation);
            QCOMPARE(v.record.mode, SessionMode::Collaborative);
            QCOMPARE(v.checkpointSeconds, 15);
            QCOMPARE(v.maxRevisionRounds, 3);
            QCOMPARE(v.tasks.size(), std::size_t{16});
            QCOMPARE(v.task("bass@s01")->state, TaskState::WaitingApproval);
            QCOMPARE(v.task("harmony@song")->state, TaskState::Succeeded);
            QCOMPARE(v.task("rhythm@s01")->state, TaskState::Running);
            QVERIFY(v.task("rhythm@s02")->dispatchIntent);
            // MG-360: the assignment history survives the reopen unchanged.
            AssignmentService assign(*store.value());
            std::string reopened;
            for (const auto& r : assign.history(v.task("bass@s02")->record.id).value())
                reopened += std::to_string(r.version) + r.actor + r.reason + assignmentToJson(r.assignment).dump() + ";";
            QCOMPARE(reopened, assignmentHistory);
            QCOMPARE(v.task("bass@s02")->assignmentVersion, 2u);
            QCOMPARE(v.task("bass@s02")->record.providerProfile, std::string("pp_0123456789abcdef"));

            auto report = svc.recoverAfterRestart(sid);
            QVERIFY(report.ok());
            QCOMPARE(report.value().moved.size(), std::size_t{2});
            QVERIFY(report.value().sessionInterrupted);
        }
        {
            auto store = SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            SessionService svc(*store.value());
            auto v = svc.load(sid).value();
            QCOMPARE(v.task("rhythm@s01")->state, TaskState::Interrupted);
            QCOMPARE(v.task("rhythm@s02")->state, TaskState::Uncertain);
            QCOMPARE(v.task("bass@s01")->state, TaskState::WaitingApproval);
            QCOMPARE(v.record.status, SessionStatus::Interrupted);
            QVERIFY(svc.recoverAfterRestart(sid).value().moved.empty());  // idempotent across reopen
            auto problems = store.value()->integrityProblems();
            QVERIFY(problems.ok());
            QVERIFY(problems.value().empty());
        }
        QCOMPARE(provider.calls(), 0);
    }

    void storeConstraintsMatchMemory() {
        QTemporaryDir dir;
        auto store = SqliteWorkspaceStore::open(utf8(dir.filePath(QStringLiteral("w.sqlite"))));
        QVERIFY(store.ok());
        QVERIFY(WorkspaceService::create(*store.value(), "Constraints").ok());
        SessionService svc(*store.value());
        DurableSessionConfig cfg;
        cfg.mode = SessionMode::Guided;
        cfg.branch = "main";
        const auto sid = svc.create(cfg, planSongDag({{"a", 1, 8}}).value(), TaskActor::user()).value().record.id;
        // A task whose session does not exist is refused by the database (foreign key).
        auto txr = store.value()->write();
        auto& tx = txr.value();
        auto t = tx->tasks(sid).value().front();
        t.id = TaskId(processIdGenerator().nextUuid().value());
        t.session = SessionId(processIdGenerator().nextUuid().value());
        QVERIFY(!tx->insertTask(t).ok());
        // Out-of-range bounds are refused.
        auto bad = tx->tasks(sid).value().front();
        bad.reason = std::string(2001, 'x');
        QVERIFY(!tx->updateTask(bad).ok());
    }
};

MG_QTEST_MAIN(test_session_sqlite, TestSessionSqlite)
#include "test_session_sqlite.moc"
