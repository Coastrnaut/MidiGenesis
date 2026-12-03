// MG-369 on a real SQLite workspace file: the start (limits, policy, plan digest, start time), the request counters and a
// recorded limit stop are identical after close and reopen; the reopened controller still refuses the next request and
// main is unchanged. Scripted fixtures only; nothing is sent to any provider.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::orch;

namespace {
std::string utf8(const QString& s) { return s.toUtf8().toStdString(); }
}  // namespace

class TestAutonomousSqlite : public QObject {
    Q_OBJECT
private slots:
    void startUsageAndStopSurviveReopen() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const std::string path = utf8(dir.filePath(QStringLiteral("workspace.sqlite")));
        ws::IdGenerator ids;
        ws::SessionId sid;
        AutonomyStart started;
        std::string mainToken;
        const auto clock = [] { return ws::UtcTime{1700000000000}; };
        {
            auto store = ws::SqliteWorkspaceStore::open(path);
            QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
            auto song = ws::WorkspaceService::create(*store.value(), "auto", ids).take();
            auto person = ws::DocumentBridge::attach(song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            QVERIFY(song.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
            mainToken = song.snapshot("main").take().token.str();
            SessionService sessions(*store.value(), ids, clock);
            ws::RequestJournal journal(*store.value(), ids, clock);
            AutonomousMode autonomy(song, sessions, journal, ids, clock);
            sid = mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto").take();
            started = autonomy.start(sid, {2, 3600, 0}, AcceptancePolicy::HoldAll, TaskActor::user(), "two requests").take();
            for (int i = 0; i < 2; ++i) {
                const auto admitted = autonomy.admit(sid, 0);
                QVERIFY2(admitted.ok(), admitted.ok() ? "" : (admitted.error().code + " " + admitted.error().message).c_str());
                std::string digest(64, 'c');
                digest[63] = static_cast<char>('0' + i);
                QVERIFY(journal.recordIntent(ws::IntentInput{mgtest::taskId(sessions, sid, "form@song"), 0, true, digest, std::nullopt,
                                                             std::nullopt, std::nullopt})
                            .ok());
            }
            QCOMPARE(autonomy.admit(sid, 0).error().code, std::string("orch.auto.limit"));
        }
        {
            auto store = ws::SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            auto song = ws::WorkspaceService::open(*store.value(), ids).take();
            SessionService sessions(*store.value(), ids, clock);
            ws::RequestJournal journal(*store.value(), ids, clock);
            AutonomousMode autonomy(song, sessions, journal, ids, clock);
            auto st = autonomy.status(sid);
            QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
            QVERIFY(st.value().start.has_value());
            QVERIFY(*st.value().start == started);
            QCOMPARE(st.value().usage.requests, std::int64_t{2});
            QCOMPARE(st.value().usage.stopped, AutonomyStop::Calls);
            QCOMPARE(autonomy.admit(sid, 0).error().code, std::string("orch.auto.limit"));
            QCOMPARE(song.snapshot("main").take().token.str(), mainToken);
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_autonomous_sqlite, TestAutonomousSqlite)
#include "test_autonomous_sqlite.moc"
