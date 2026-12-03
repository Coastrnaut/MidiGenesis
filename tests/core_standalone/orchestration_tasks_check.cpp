// MG-357..MG-361 Qt-free check: the durable orchestration task model links and runs against mg_core alone (built and
// run in every preset, including the core-only one). No provider is ever called.
#include "mg_test_main.h"
#include <cstdio>

#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/orchestration/task_lifecycle.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}
}  // namespace

MG_TEST_MAIN(orchestration_tasks_check) {
    using namespace mg;
    using namespace mg::orch;

    // MG-357: allowed table, a user-only move, restart rule, projection.
    int accepted = 0;
    for (auto from : allTaskStates())
        for (auto to : allTaskStates())
            if (findTaskTransition(from, to)) ++accepted;
    check(accepted == 23, "23 allowed pairs");
    check(!checkTaskTransition(TaskState::WaitingApproval, TaskState::Succeeded, TaskActor::systemActor()).ok(), "system cannot approve");
    check(checkTaskTransition(TaskState::WaitingApproval, TaskState::Succeeded, TaskActor::user()).ok(), "user approves");
    check(restartTarget(TaskState::Running, true) == TaskState::Uncertain, "restart uncertain");
    check(restartTarget(TaskState::Running, false) == TaskState::Interrupted, "restart interrupted");
    check(!restartTarget(TaskState::Ready, true).has_value(), "restart leaves ready");
    check(workspaceStatusOf(TaskState::WaitingApproval) == "waiting_review", "projection");

    // MG-358: default plan, cycle refusal, readiness.
    auto plan = planSongDag({{"intro", 1, 4}, {"verse", 5, 12}, {"chorus", 13, 20}});
    check(plan.ok() && plan.value().tasks().size() == 16, "3-section plan has 16 tasks");
    if (plan.ok()) {
        auto g = plan.value();
        check(!g.addDependency("form@song", "review@song").ok(), "cycle refused");
        const auto r = readyTasks(g, {});
        check(r.ready.size() == 1 && r.ready.front() == "form@song", "form ready first");
        check(g.independent("bass@s02", "rhythm@s02"), "bass and rhythm independent");
    }

    // MG-359: durable session on the in-memory store: create, run a task, "crash", recover, reload.
    {
        ws::MemoryWorkspaceStore store;
        auto workspace = ws::WorkspaceService::create(store, "core check");
        check(workspace.ok(), "workspace");
        SessionService svc(store);
        DurableSessionConfig cfg;
        cfg.branch = "main";
        auto created = svc.create(cfg, planSongDag({{"a", 1, 8}}).value(), TaskActor::user());
        check(created.ok() && created.value().tasks.size() == 8, "session created with 8 tasks");
        if (created.ok()) {
            const auto sid = created.value().record.id;
            const auto form = created.value().task("form@song")->record.id;
            check(svc.transition(form, TaskState::Queued, 0, TaskState::Ready, TaskActor::systemActor(), "").ok(), "ready");
            check(svc.transition(form, TaskState::Ready, 1, TaskState::Running, TaskActor::systemActor(), "").ok(), "running");
            check(svc.markDispatchIntent(form, 2).ok(), "dispatch intent");
            auto report = svc.recoverAfterRestart(sid);
            check(report.ok() && report.value().moved.size() == 1 && report.value().sessionInterrupted, "recovered");
            auto loaded = svc.load(sid);
            check(loaded.ok() && loaded.value().task("form@song")->state == TaskState::Uncertain, "uncertain after restart");
            // MG-360: reassign a queued task; no revision is written.
            AssignmentService assign(store);
            const auto before = store.read().value()->maxSequence().value();
            auto bassTask = loaded.value().task("bass@s01");
            auto next = bassTask->assignment;
            next.seed = 1234;
            auto r = assign.reassign(bassTask->record.id, 1, next, TaskActor::user(), "new take");
            check(r.ok() && r.value().version == 2, "reassigned to version 2");
            check(store.read().value()->maxSequence().value() == before, "no revision written by reassignment");
            check(!assign.reassign(bassTask->record.id, 1, next, TaskActor::user(), "stale").ok(), "stale version refused");
        }
    }

    if (failures) return 1;
    std::printf("orchestration_tasks_check: OK\n");
    return 0;
}
