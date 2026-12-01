// MG-357..MG-361 Qt-free check: the durable orchestration task model links and runs against mg_core alone (built and
// run in every preset, including the core-only one). No provider is ever called.
#include <cstdio>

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

int main() {
    using namespace mg;
    using namespace mg::orch;

    // MG-357: allowed table, a user-only move, restart rule, projection.
    int accepted = 0;
    for (auto from : allTaskStates())
        for (auto to : allTaskStates())
            if (findTaskTransition(from, to)) ++accepted;
    check(accepted == 23, "23 allowed pairs");
    check(!checkTaskTransition(TaskState::WaitingApproval, TaskState::Succeeded, TaskActor::system()).ok(), "system cannot approve");
    check(checkTaskTransition(TaskState::WaitingApproval, TaskState::Succeeded, TaskActor::user()).ok(), "user approves");
    check(restartTarget(TaskState::Running, true) == TaskState::Uncertain, "restart uncertain");
    check(restartTarget(TaskState::Running, false) == TaskState::Interrupted, "restart interrupted");
    check(!restartTarget(TaskState::Ready, true).has_value(), "restart leaves ready");
    check(workspaceStatusOf(TaskState::WaitingApproval) == "waiting_review", "projection");

    if (failures) return 1;
    std::printf("orchestration_tasks_check: OK\n");
    return 0;
}
