// MG-367 on a real SQLite workspace file: the plan approval and every patch decision (approve, reject, revise) are
// listed identically after close and reopen; the approved candidate is the only new version of the target branch and
// the reopened session still refuses agent decisions. Scripted fixtures only; nothing is sent anywhere.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::orch;

namespace {
std::string utf8(const QString& s) { return s.toUtf8().toStdString(); }
std::string describe(const std::vector<ModeDecision>& ds) {
    std::string s;
    for (const auto& d : ds) s += modeDecisionToJson(d).dump() + d.event.str() + std::to_string(d.at.ms) + "\n";
    return s;
}
}  // namespace

class TestGuidedSqlite : public QObject {
    Q_OBJECT
private slots:
    void decisionsSurviveReopen() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const std::string path = utf8(dir.filePath(QStringLiteral("workspace.sqlite")));
        ws::SessionId sid;
        std::string before, head;
        ws::IdGenerator ids;
        {
            auto store = ws::SqliteWorkspaceStore::open(path);
            QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
            auto song = ws::WorkspaceService::create(*store.value(), "guided", ids).take();
            auto person = ws::DocumentBridge::attach(song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            SessionService sessions(*store.value(), ids, mgtest::StepClock{});
            GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
            sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
            const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
                auto r = guided.transition(t, from, n, to, a, "sqlite");
                if (!r.ok()) return r.error();
                return okStatus();
            };
            auto move = [&](const std::string& k, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, k, to, a, gated); };
            QVERIFY(guided.decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "plan ok").ok());
            for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
                QVERIFY(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
                QVERIFY(move(k, TaskState::Running, TaskActor::systemActor()).ok());
                QVERIFY(move(k, TaskState::Succeeded, TaskActor::systemActor()).ok());
            }
            std::vector<StoredCandidate> cs;
            for (const char* k : {"bass@s01", "bass@s02", "bass@s03"}) {
                QVERIFY(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
                QVERIFY(move(k, TaskState::Running, TaskActor::systemActor()).ok());
                auto c = mgtest::produceCandidate(song, sessions, sid, k, "main");
                QVERIFY2(c.ok(), c.ok() ? "" : c.error().message.c_str());
                cs.push_back(c.value());
                QVERIFY(move(k, TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
            }
            QVERIFY(guided.decidePatch(sid, person, cs[0].recordHash, DecisionChoice::Approve, TaskActor::user(), "yes").ok());
            QVERIFY(guided.decidePatch(sid, person, cs[1].recordHash, DecisionChoice::Reject, TaskActor::user(), "no").ok());
            QVERIFY(guided.decidePatch(sid, person, cs[2].recordHash, DecisionChoice::Revise, TaskActor::user(), "again").ok());
            before = describe(guided.status(sid).take().decisions);
            head = song.snapshot("main").take().token.str();
        }
        {
            auto store = ws::SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            auto song = ws::WorkspaceService::open(*store.value(), ids).take();
            SessionService sessions(*store.value(), ids);
            GuidedMode guided(song, sessions, ids);
            auto st = guided.status(sid);
            QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
            QCOMPARE(describe(st.value().decisions), before);
            QCOMPARE(st.value().decisions.size(), std::size_t{4});
            QVERIFY(st.value().planApproved);
            QCOMPARE(song.snapshot("main").take().token.str(), head);
            QCOMPARE(sessions.load(sid).take().task("bass@s03")->state, TaskState::Queued);
            auto person = ws::DocumentBridge::attach(song).take();
            auto cs = listCandidates(song, sessions.load(sid).take().task("bass@s02")->record.id).take();
            QCOMPARE(cs.size(), std::size_t{1});
            auto refused = guided.decidePatch(sid, person, cs.front().recordHash, DecisionChoice::Approve, TaskActor::agent("reviewer"), "");
            QCOMPARE(refused.error().code, std::string("orch.guided.not_permitted"));
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_guided_sqlite, TestGuidedSqlite)
#include "test_guided_sqlite.moc"
