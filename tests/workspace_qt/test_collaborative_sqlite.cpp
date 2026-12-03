// MG-368 on a real SQLite workspace file: milestones, milestone decisions and staging records are identical after
// close and reopen, the reopened session still gates starts by milestone, and main is unchanged. Scripted fixtures only.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::orch;

namespace {
std::string utf8(const QString& s) { return s.toUtf8().toStdString(); }
std::string describe(const CollaborativeStatus& st) {
    std::string s = std::to_string(st.milestonesVersion) + (st.planApproved ? "A" : "-");
    for (const auto& m : st.milestones) s += "|" + m.milestone.name + ":" + std::string(milestoneStateName(m.state));
    for (const auto& d : st.decisions) s += "\n" + modeDecisionToJson(d).dump();
    for (const auto& g : st.staged) s += "\n" + g.task.str() + g.candidate + g.revision.str() + g.author;
    return s;
}
}  // namespace

class TestCollaborativeSqlite : public QObject {
    Q_OBJECT
private slots:
    void milestonesAndStagingSurviveReopen() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const std::string path = utf8(dir.filePath(QStringLiteral("workspace.sqlite")));
        ws::IdGenerator ids;
        ws::SessionId sid;
        std::string before, mainToken;
        {
            auto store = ws::SqliteWorkspaceStore::open(path);
            QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
            auto song = ws::WorkspaceService::create(*store.value(), "collab", ids).take();
            auto person = ws::DocumentBridge::attach(song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            QVERIFY(song.createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
            mainToken = song.snapshot("main").take().token.str();
            SessionService sessions(*store.value(), ids, mgtest::StepClock{});
            CollaborativeMode collab(song, sessions, ids, mgtest::StepClock{});
            sid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "draft-1").take();
            const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
                auto r = collab.transition(t, from, n, to, a, "sqlite");
                if (!r.ok()) return r.error();
                return okStatus();
            };
            auto move = [&](const std::string& k, TaskState to) { return mgtest::moveTask(sessions, sid, k, to, TaskActor::systemActor(), gated); };
            QVERIFY(collab.decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "").ok());
            std::vector<Milestone> ms = {{"Foundation", {"form@song", "harmony@song", "motif@song"}}, {"Rest", {}}};
            const auto planned = sessions.load(sid).take();
            for (const auto& t : planned.tasks)
                if (t.key != "form@song" && t.key != "harmony@song" && t.key != "motif@song") ms[1].tasks.push_back(t.key);
            QVERIFY(collab.defineMilestones(sid, ms, TaskActor::user()).ok());
            for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
                QVERIFY(move(k, TaskState::Ready).ok());
                QVERIFY(move(k, TaskState::Running).ok());
                QVERIFY(move(k, TaskState::Succeeded).ok());
            }
            QVERIFY(collab.decideMilestone(sid, "Foundation", DecisionChoice::Approve, TaskActor::user(), "ok").ok());
            QVERIFY(move("bass@s01", TaskState::Ready).ok());
            QVERIFY(move("bass@s01", TaskState::Running).ok());
            auto c = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "draft-1").take();
            QVERIFY(collab.stage(sid, c.recordHash).take().outcome == StagingOutcome::Staged);
            // A second result is held: the person edited the draft after it was made.
            QVERIFY(move("bass@s02", TaskState::Ready).ok());
            QVERIFY(move("bass@s02", TaskState::Running).ok());
            auto c2 = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "draft-1", 45).take();
            auto draftPerson = ws::DocumentBridge::attach(song, "draft-1").take();
            auto edited = draftPerson.score();
            edited.tracks[0].notes[19].velocity = 44;
            QVERIFY(draftPerson.edit(edited, "my edit").ok());
            QVERIFY(collab.stage(sid, c2.recordHash).take().outcome == StagingOutcome::Held);
            before = describe(collab.status(sid).take());
        }
        {
            auto store = ws::SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            auto song = ws::WorkspaceService::open(*store.value(), ids).take();
            SessionService sessions(*store.value(), ids);
            CollaborativeMode collab(song, sessions, ids);
            auto st = collab.status(sid);
            QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
            QCOMPARE(describe(st.value()), before);
            QCOMPARE(st.value().held.size(), std::size_t{1});  // listed after the decisions read is released
            QCOMPARE(st.value().held.front().candidates.size(), std::size_t{1});
            QCOMPARE(song.snapshot("main").take().token.str(), mainToken);
            // "Rest" is open, nothing locked; a later milestone would still be gated.
            QCOMPARE(st.value().milestones[1].state, MilestoneState::Open);
            auto mainPerson = ws::DocumentBridge::attach(song).take();
            QCOMPARE(collab.promote(sid, mainPerson, TaskActor::user(), "").error().code, std::string("orch.collab.not_ready"));
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_collaborative_sqlite, TestCollaborativeSqlite)
#include "test_collaborative_sqlite.moc"
