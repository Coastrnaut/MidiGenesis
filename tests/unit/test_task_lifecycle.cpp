// MG-357 task lifecycle (Qt-free contract in mg_core): the nine states, the exhaustive allowed/invalid transition
// matrix, user-only moves, the restart rule, transition records and history replay, and the projection onto the MG-319
// workspace tasks.status vocabulary.
#include "mg_test_main.h"
#include <QtTest>

#include <set>
#include <string>
#include <utility>

#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/ids.h"

using namespace mg;
using namespace mg::orch;

namespace {
ws::TaskId taskId() {
    static ws::IdGenerator gen;
    return gen.next<ws::IdKind::Task>().value();
}
using Pair = std::pair<TaskState, TaskState>;
const std::set<Pair>& expectedPairs() {
    using S = TaskState;
    static const std::set<Pair> p = {
        {S::Queued, S::Ready},           {S::Queued, S::Cancelled},       {S::Ready, S::Running},
        {S::Ready, S::Queued},           {S::Ready, S::Cancelled},        {S::Running, S::WaitingApproval},
        {S::Running, S::Succeeded},      {S::Running, S::Failed},         {S::Running, S::Interrupted},
        {S::Running, S::Uncertain},      {S::Running, S::Cancelled},      {S::WaitingApproval, S::Succeeded},
        {S::WaitingApproval, S::Failed}, {S::WaitingApproval, S::Queued}, {S::WaitingApproval, S::Cancelled},
        {S::Failed, S::Queued},          {S::Failed, S::Cancelled},       {S::Interrupted, S::Queued},
        {S::Interrupted, S::Cancelled},  {S::Uncertain, S::Queued},       {S::Uncertain, S::Failed},
        {S::Uncertain, S::WaitingApproval}, {S::Uncertain, S::Cancelled}};
    return p;
}
std::string code(const Status& s) { return s.ok() ? std::string() : s.error().code; }
}  // namespace

class TestTaskLifecycle : public QObject {
    Q_OBJECT
private slots:
    void namesRoundTrip() {
        static_assert(kTaskStateCount == 9);
        QCOMPARE(allTaskStates().size(), std::size_t{9});
        std::set<std::string> names;
        for (auto s : allTaskStates()) {
            const std::string n(taskStateName(s));
            names.insert(n);
            QCOMPARE(taskStateFromName(n), std::optional<TaskState>(s));
        }
        QCOMPARE(names.size(), std::size_t{9});
        QVERIFY(names.count("waiting_approval"));
        QVERIFY(!taskStateFromName("Queued"));
        QVERIFY(!taskStateFromName("waiting_review"));
        QVERIFY(!taskStateFromName(""));
        QVERIFY(isFinalTaskState(TaskState::Succeeded));
        QVERIFY(isFinalTaskState(TaskState::Cancelled));
        QVERIFY(!isFinalTaskState(TaskState::Failed));
        QVERIFY(!isFinalTaskState(TaskState::Uncertain));
    }

    // SC-001: all 81 pairs; exactly the 23 table pairs are accepted for some actor.
    void exhaustiveMatrix() {
        QCOMPARE(taskTransitionTable().size(), std::size_t{23});
        int accepted = 0, refused = 0;
        const TaskActor actors[] = {TaskActor::user(), TaskActor::systemActor(), TaskActor::agent("harmony_specialist")};
        for (auto from : allTaskStates())
            for (auto to : allTaskStates()) {
                const bool expected = expectedPairs().count({from, to}) > 0;
                QCOMPARE(findTaskTransition(from, to) != nullptr, expected);
                bool any = false;
                for (const auto& a : actors) {
                    const auto st = checkTaskTransition(from, to, a);
                    if (st.ok()) any = true;
                    else if (!expected) QCOMPARE(code(st), std::string("orch.task.transition"));
                }
                QCOMPARE(any, expected);
                expected ? ++accepted : ++refused;
            }
        QCOMPARE(accepted, 23);
        QCOMPARE(refused, 58);
        for (auto s : allTaskStates()) QCOMPARE(code(checkTaskTransition(s, s, TaskActor::user())), std::string("orch.task.transition"));
        for (auto to : allTaskStates()) {
            QVERIFY(!checkTaskTransition(TaskState::Succeeded, to, TaskActor::user()).ok());
            QVERIFY(!checkTaskTransition(TaskState::Cancelled, to, TaskActor::systemActor()).ok());
        }
        // Cannot skip the ready state or jump to a result.
        QCOMPARE(code(checkTaskTransition(TaskState::Queued, TaskState::Running, TaskActor::systemActor())), std::string("orch.task.transition"));
        QCOMPARE(code(checkTaskTransition(TaskState::Queued, TaskState::Succeeded, TaskActor::user())), std::string("orch.task.transition"));
    }

    // SC-002: the seven user-only moves.
    void userOnlyMoves() {
        const Pair userOnly[] = {{TaskState::WaitingApproval, TaskState::Succeeded}, {TaskState::WaitingApproval, TaskState::Failed},
                                 {TaskState::WaitingApproval, TaskState::Queued},    {TaskState::Failed, TaskState::Queued},
                                 {TaskState::Interrupted, TaskState::Queued},        {TaskState::Uncertain, TaskState::Queued},
                                 {TaskState::Uncertain, TaskState::Failed}};
        int count = 0;
        for (const auto& [f, t] : userOnly) {
            QVERIFY(checkTaskTransition(f, t, TaskActor::user()).ok());
            QCOMPARE(code(checkTaskTransition(f, t, TaskActor::systemActor())), std::string("orch.task.actor"));
            QCOMPARE(code(checkTaskTransition(f, t, TaskActor::agent("reviewer"))), std::string("orch.task.actor"));
            ++count;
        }
        QCOMPARE(count, 7);
        int tableUserOnly = 0;
        for (const auto& row : taskTransitionTable())
            if (row.user && !row.system && !row.agent) ++tableUserOnly;
        QCOMPARE(tableUserOnly, 7);
        // Cancel: user and system, never an agent.
        for (const auto& row : taskTransitionTable())
            if (row.to == TaskState::Cancelled) {
                QVERIFY(row.user && row.system && !row.agent);
                QCOMPARE(std::string(row.move), std::string("cancel"));
            }
        // Only the system marks interrupted/uncertain and reconciles.
        QCOMPARE(code(checkTaskTransition(TaskState::Running, TaskState::Uncertain, TaskActor::agent("lead_composer"))), std::string("orch.task.actor"));
        QVERIFY(checkTaskTransition(TaskState::Uncertain, TaskState::WaitingApproval, TaskActor::systemActor()).ok());
        QCOMPARE(code(checkTaskTransition(TaskState::Uncertain, TaskState::WaitingApproval, TaskActor::user())), std::string("orch.task.actor"));
        // Agents may start and report outcomes.
        QVERIFY(checkTaskTransition(TaskState::Ready, TaskState::Running, TaskActor::agent("bass_specialist")).ok());
        QVERIFY(checkTaskTransition(TaskState::Running, TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
    }

    void actorLabels() {
        QCOMPARE(TaskActor::user().label(), std::string("user"));
        QCOMPARE(TaskActor::systemActor().label(), std::string("system"));
        QCOMPARE(TaskActor::agent("harmony_specialist").label(), std::string("agent:harmony_specialist"));
        for (const char* good : {"user", "system", "agent:coordinator"}) {
            auto a = parseTaskActor(good);
            QVERIFY2(a.ok(), good);
            QCOMPARE(a.value().label(), std::string(good));
        }
        for (const char* bad : {"", "User", "agent:", "agent:unknown_role", "agent:Harmony", "admin", "agent:harmony_specialist "}) {
            auto a = parseTaskActor(bad);
            QVERIFY2(!a.ok(), bad);
            QCOMPARE(a.error().code, std::string("orch.task.actor_label"));
        }
        QCOMPARE(code(checkTaskTransition(TaskState::Ready, TaskState::Running, TaskActor::agent("not_a_role"))), std::string("orch.task.actor_label"));
    }

    // SC-003: 9 states x {sent, not sent}.
    void restartRule() {
        int changed = 0;
        for (auto s : allTaskStates())
            for (bool sent : {false, true}) {
                const auto t = restartTarget(s, sent);
                if (s == TaskState::Running) {
                    QVERIFY(t.has_value());
                    QCOMPARE(*t, sent ? TaskState::Uncertain : TaskState::Interrupted);
                    QVERIFY(checkTaskTransition(s, *t, TaskActor::systemActor()).ok());
                    ++changed;
                } else {
                    QVERIFY(!t.has_value());
                }
            }
        QCOMPARE(changed, 2);
    }

    void transitionRecords() {
        const auto id = taskId();
        auto t = makeTaskTransition(id, 1, TaskState::Queued, TaskState::Ready, TaskActor::systemActor(), "prerequisites met");
        QVERIFY(t.ok());
        QCOMPARE(t.value().actor, std::string("system"));
        QVERIFY(makeTaskTransition(id, 1, TaskState::Queued, TaskState::Ready, TaskActor::systemActor(), std::string(2000, 'x')).ok());
        QVERIFY(makeTaskTransition(id, 1, TaskState::Queued, TaskState::Ready, TaskActor::systemActor(), "tab\tok").ok());
        auto longReason = makeTaskTransition(id, 1, TaskState::Queued, TaskState::Ready, TaskActor::systemActor(), std::string(2001, 'x'));
        QCOMPARE(longReason.error().code, std::string("orch.task.reason"));
        auto ctrl = makeTaskTransition(id, 1, TaskState::Queued, TaskState::Ready, TaskActor::systemActor(), "line\nbreak");
        QCOMPARE(ctrl.error().code, std::string("orch.task.reason"));
        auto seq0 = makeTaskTransition(id, 0, TaskState::Queued, TaskState::Ready, TaskActor::systemActor(), "");
        QCOMPARE(seq0.error().code, std::string("orch.task.sequence"));
        auto nullTask = makeTaskTransition(ws::TaskId{}, 1, TaskState::Queued, TaskState::Ready, TaskActor::systemActor(), "");
        QCOMPARE(nullTask.error().code, std::string("orch.task.task"));
        auto illegal = makeTaskTransition(id, 1, TaskState::Queued, TaskState::Running, TaskActor::systemActor(), "");
        QCOMPARE(illegal.error().code, std::string("orch.task.transition"));
        auto actor = makeTaskTransition(id, 1, TaskState::WaitingApproval, TaskState::Succeeded, TaskActor::agent("reviewer"), "");
        QCOMPARE(actor.error().code, std::string("orch.task.actor"));
        const Json j = taskTransitionToJson(t.value());
        QCOMPARE(j["from"].asString(), std::string("queued"));
        QCOMPARE(j["to"].asString(), std::string("ready"));
        QCOMPARE(j["task"].asString(), id.str());
        QCOMPARE(j["sequence"].asInt(), std::int64_t{1});
    }

    void historyReplay() {
        const auto id = taskId();
        std::vector<TaskTransition> h;
        const std::pair<TaskState, TaskActor> steps[] = {{TaskState::Ready, TaskActor::systemActor()},
                                                         {TaskState::Running, TaskActor::agent("melody_specialist")},
                                                         {TaskState::WaitingApproval, TaskActor::agent("melody_specialist")},
                                                         {TaskState::Succeeded, TaskActor::user()}};
        TaskState cur = TaskState::Queued;
        std::uint32_t seq = 0;
        for (const auto& [to, actor] : steps) {
            auto r = makeTaskTransition(id, ++seq, cur, to, actor, "step");
            QVERIFY(r.ok());
            h.push_back(r.value());
            cur = to;
        }
        QCOMPARE(replayTaskHistory(id, {}).value(), TaskState::Queued);
        auto ok = replayTaskHistory(id, h);
        QVERIFY(ok.ok());
        QCOMPARE(ok.value(), TaskState::Succeeded);

        auto gap = h;
        gap[2].sequence = 4;
        QCOMPARE(replayTaskHistory(id, gap).error().code, std::string("orch.task.history"));
        auto mismatch = h;
        mismatch[1].from = TaskState::Queued;
        QCOMPARE(replayTaskHistory(id, mismatch).error().code, std::string("orch.task.history"));
        auto other = h;
        other[0].task = taskId();
        QCOMPARE(replayTaskHistory(id, other).error().code, std::string("orch.task.history"));
        auto forgedActor = h;
        forgedActor[3].actor = "agent:reviewer";  // an agent approving
        QCOMPARE(replayTaskHistory(id, forgedActor).error().code, std::string("orch.task.history"));
        auto badActor = h;
        badActor[0].actor = "root";
        QCOMPARE(replayTaskHistory(id, badActor).error().code, std::string("orch.task.history"));
        auto illegal = h;
        illegal[0].to = TaskState::Running;
        illegal[1].from = TaskState::Running;
        QCOMPARE(replayTaskHistory(id, illegal).error().code, std::string("orch.task.history"));
        auto afterFinal = h;
        afterFinal.push_back({id, 5, TaskState::Succeeded, TaskState::Queued, "user", ""});
        QCOMPARE(replayTaskHistory(id, afterFinal).error().code, std::string("orch.task.history"));
    }

    // SC-004: projection onto MG-319 tasks.status and back.
    void workspaceProjection() {
        const std::set<std::string> legacy = {"queued", "running", "waiting_review", "approved", "rejected",
                                              "failed", "interrupted", "uncertain", "cancelled", "skipped"};
        for (auto s : allTaskStates()) {
            const std::string w(workspaceStatusOf(s));
            QVERIFY2(legacy.count(w), w.c_str());
            const auto back = taskStateFromWorkspaceStatus(w);
            QVERIFY(back.has_value());
            if (s == TaskState::Ready) QCOMPARE(back->state, TaskState::Queued);  // ready is never inferred
            else QCOMPARE(back->state, s);
        }
        QCOMPARE(std::string(workspaceStatusOf(TaskState::WaitingApproval)), std::string("waiting_review"));
        QCOMPARE(std::string(workspaceStatusOf(TaskState::Succeeded)), std::string("approved"));
        for (const auto& l : legacy) QVERIFY2(taskStateFromWorkspaceStatus(l).has_value(), l.c_str());
        QCOMPARE(taskStateFromWorkspaceStatus("rejected")->state, TaskState::Failed);
        QCOMPARE(std::string(taskStateFromWorkspaceStatus("rejected")->reason), std::string("rejected"));
        QCOMPARE(taskStateFromWorkspaceStatus("skipped")->state, TaskState::Cancelled);
        QCOMPARE(std::string(taskStateFromWorkspaceStatus("skipped")->reason), std::string("skipped"));
        QVERIFY(!taskStateFromWorkspaceStatus("ready"));
        QVERIFY(!taskStateFromWorkspaceStatus("done"));
    }

    void tableJson() {
        const Json j = taskTransitionTableToJson();
        QCOMPARE(j.dump(), taskTransitionTableToJson().dump());
        QCOMPARE(j["schema"].asString(), std::string(kTaskLifecycleSchema));
        QCOMPARE(j["states"].asArray().size(), std::size_t{9});
        QCOMPARE(j["final"].asArray().size(), std::size_t{2});
        QCOMPARE(j["transitions"].asArray().size(), std::size_t{23});
        const Json& approve = j["transitions"].asArray()[11];
        QCOMPARE(approve["move"].asString(), std::string("approve"));
        QCOMPARE(approve["actors"].asArray().size(), std::size_t{1});
        QCOMPARE(approve["actors"].asArray()[0].asString(), std::string("user"));
        const Json& cancel = j["transitions"].asArray()[1];
        QCOMPARE(cancel["actors"].dump(), std::string("[\"user\",\"system\"]"));
    }
};

MG_QTEST_APPLESS_MAIN(test_task_lifecycle, TestTaskLifecycle)
#include "test_task_lifecycle.moc"
