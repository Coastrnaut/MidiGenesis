// MG-371 on a real SQLite workspace file: the cancellation record (cancelled tasks, request in flight, abandoned
// never-sent request, kept count) is identical after close and reopen; the in-flight request becomes an unresolved
// MG-341 decision after recovery and is never retried; no request is admitted for the cancelled session.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/cancellation.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::orch;

namespace {
std::string utf8(const QString& s) { return s.toUtf8().toStdString(); }
}  // namespace

class TestCancellationSqlite : public QObject {
    Q_OBJECT
private slots:
    void recordSurvivesReopen() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const std::string path = utf8(dir.filePath(QStringLiteral("workspace.sqlite")));
        ws::IdGenerator ids;
        ws::SessionId sid;
        ws::AttemptId inFlight;
        CancellationRecord before;
        {
            auto store = ws::SqliteWorkspaceStore::open(path);
            QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
            auto song = ws::WorkspaceService::create(*store.value(), "cancel", ids).take();
            auto person = ws::DocumentBridge::attach(song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            QVERIFY(song.createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
            SessionService sessions(*store.value(), ids, mgtest::StepClock{});
            ws::RequestJournal journal(*store.value(), ids, mgtest::StepClock{});
            SessionCanceller canceller(song, sessions, journal, ids, mgtest::StepClock{});
            sid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "draft-1").take();
            auto move = [&](const std::string& k, TaskState to) { return mgtest::moveTask(sessions, sid, k, to, TaskActor::systemActor()); };
            for (TaskState s : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) QVERIFY(move("form@song", s).ok());
            QVERIFY(move("rhythm@s01", TaskState::Ready).ok());
            QVERIFY(move("rhythm@s01", TaskState::Running).ok());
            const auto task = mgtest::taskId(sessions, sid, "rhythm@s01");
            inFlight = journal.recordIntent(ws::IntentInput{task, 10, true, std::string(64, 'e'), std::nullopt, std::nullopt, std::nullopt})
                           .take()
                           .attempt;
            QVERIFY(journal.beginDispatch(inFlight).ok());
            QVERIFY(journal.recordIntent(ws::IntentInput{task, 10, true, std::string(64, 'f'), std::nullopt, std::nullopt, std::nullopt}).ok());
            CancellationSignal signal;
            before = canceller.cancel(sid, signal, TaskActor::user(), "wrong direction").take();
            QCOMPARE(before.inFlight, std::vector<ws::AttemptId>{inFlight});
            QCOMPARE(before.abandoned.size(), std::size_t{1});
        }
        {
            auto store = ws::SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            auto song = ws::WorkspaceService::open(*store.value(), ids).take();
            SessionService sessions(*store.value(), ids);
            ws::RequestJournal journal(*store.value(), ids);
            SessionCanceller canceller(song, sessions, journal, ids);
            auto rec = canceller.record(sid);
            QVERIFY(rec.ok() && rec.value().has_value());
            QVERIFY(*rec.value() == before);
            QCOMPARE(canceller.admit(sid).error().code, std::string("orch.cancel.cancelled"));
            QVERIFY(journal.recover().ok());
            bool unknown = false;
            const auto decisions = journal.pendingDecisions(10).take();
            for (const auto& d : decisions)
                if (d.attempt.id == inFlight) unknown = d.outcome == ws::Outcome::Unknown;
            QVERIFY(unknown);
            QCOMPARE(store.value()->read().take()->attemptsForSession(sid).take().size(), std::size_t{2});
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_cancellation_sqlite, TestCancellationSqlite)
#include "test_cancellation_sqlite.moc"
