// MG-370 on a real SQLite workspace file: the app stops while a pause is pending (a task still running with a
// dispatched request); after reopen, recovery marks the task uncertain and the session interrupted, the pause request is
// still recorded, resume keeps completed work, sends nothing and leaves the unknown request to the person.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/pause_resume.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::orch;

namespace {
std::string utf8(const QString& s) { return s.toUtf8().toStdString(); }
}  // namespace

class TestPauseResumeSqlite : public QObject {
    Q_OBJECT
private slots:
    void crashWhilePausingThenResume() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const std::string path = utf8(dir.filePath(QStringLiteral("workspace.sqlite")));
        ws::IdGenerator ids;
        ws::SessionId sid;
        ws::AttemptId sent;
        std::string formHistory;
        {
            auto store = ws::SqliteWorkspaceStore::open(path);
            QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
            auto song = ws::WorkspaceService::create(*store.value(), "pause", ids).take();
            auto person = ws::DocumentBridge::attach(song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            QVERIFY(song.createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
            SessionService sessions(*store.value(), ids, mgtest::StepClock{});
            ws::RequestJournal journal(*store.value(), ids, mgtest::StepClock{});
            PauseControl pause(song, sessions, journal, ids, mgtest::StepClock{});
            sid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "draft-1").take();
            auto move = [&](const std::string& k, TaskState to) { return mgtest::moveTask(sessions, sid, k, to, TaskActor::systemActor()); };
            for (TaskState s : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) QVERIFY(move("form@song", s).ok());
            QVERIFY(move("rhythm@s01", TaskState::Ready).ok());
            QVERIFY(move("rhythm@s01", TaskState::Running).ok());
            auto v = sessions.load(sid).take();
            QVERIFY(sessions.markDispatchIntent(v.task("rhythm@s01")->record.id, v.task("rhythm@s01")->transitionCount()).ok());
            sent = journal.recordIntent(ws::IntentInput{v.task("rhythm@s01")->record.id, 10, true, std::string(64, 'd'), std::nullopt,
                                                        std::nullopt, std::nullopt})
                       .take()
                       .attempt;
            QVERIFY(journal.beginDispatch(sent).ok());
            QCOMPARE(pause.requestPause(sid, TaskActor::user(), "stop for today").take().state.phase, PausePhase::Pausing);
            const auto viewBefore = sessions.load(sid).take();
            for (const auto& h : viewBefore.task("form@song")->history) formHistory += taskTransitionToJson(h).dump();
            // The process stops here.
        }
        {
            auto store = ws::SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            auto song = ws::WorkspaceService::open(*store.value(), ids).take();
            SessionService sessions(*store.value(), ids);
            ws::RequestJournal journal(*store.value(), ids);
            PauseControl pause(song, sessions, journal, ids);
            QVERIFY(sessions.recoverAfterRestart(sid).ok());
            QVERIFY(journal.recover().ok());
            QCOMPARE(pause.state(sid).take().phase, PausePhase::Paused);  // interrupted
            const auto attemptsBefore = store.value()->read().take()->attemptsForSession(sid).take().size();
            auto plan = pause.resumePlan(sid).take();
            QCOMPARE(plan.uncertain, std::vector<std::string>{"rhythm@s01"});
            auto rep = pause.resume(sid, TaskActor::user());
            QVERIFY2(rep.ok(), rep.ok() ? "" : rep.error().message.c_str());
            QCOMPARE(rep.value().pendingRequests, std::vector<ws::AttemptId>{sent});
            std::string after;
            const auto viewAfter = sessions.load(sid).take();
            for (const auto& h : viewAfter.task("form@song")->history) after += taskTransitionToJson(h).dump();
            QCOMPARE(after, formHistory);
            QCOMPARE(store.value()->read().take()->attemptsForSession(sid).take().size(), attemptsBefore);
            QCOMPARE(pause.admitTask(sessions.load(sid).take().task("rhythm@s01")->record.id).error().code, std::string("orch.pause.unknown_request"));
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_pause_resume_sqlite, TestPauseResumeSqlite)
#include "test_pause_resume_sqlite.moc"
