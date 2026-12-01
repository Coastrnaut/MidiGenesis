# Implementation Plan: MG-357 Task lifecycle

**Branch**: worktree branch (spec dir `357-mg-357-task-lifecycle`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Dependency divergence**: This feature does not use its sequencing predecessor, MG-356. It is a self-contained Qt-free contract, built in parallel under autocreator.md section 7. Persistence belongs to MG-359.

## Summary

The pure lifecycle contract lives in `include/midigenesis/orchestration/task_lifecycle.h` and `src/orchestration/task_lifecycle.cpp` (mg_core). It provides:

- the nine `TaskState` values, with stable names
- one static allowed-transition table, with named moves and permitted actors
- the actor check
- transition records, with reason validation
- the restart rule
- history replay and validation
- the projection onto the MG-319 `tasks.status` vocabulary, and the reverse mapping for legacy rows
- a deterministic JSON export of the table

It uses no storage, no clock and no network.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX. The CI compiler is VS 2022, so compile-time constants are compared with `static_assert`.
**Primary Dependencies**: mg_core only:
- `core/json.h` and `core/result.h`
- `workspace/ids.h`, for the typed `TaskId`
- `orchestration/role.h`, to check agent role ids against the 20 built-in profiles

**Storage**: none. MG-359 persists states and records.
**Testing**:
- `tests/unit/test_task_lifecycle.cpp`: QtTest, the exhaustive 81-pair matrix.
- `tests/core_standalone/orchestration_tasks_check.cpp`: Qt-free, registered as `core.orchestration_tasks` in every preset. MG-358..361 extend the same check.

**Target Platform**: Windows x64.
**Performance Goals**: not relevant (lookups over 23 entries).
**Constraints**: deterministic. No Qt, network or filesystem in mg_core.
**Scale/Scope**: 9 states, 23 allowed pairs, 7 user-only moves.

## Constitution Check

| Principle | Assessment | Result |
|---|---|---|
| I, native toolchain | MSVC and CMake only. | Pass |
| II, offline deterministic core | Pure functions, no I/O. | Pass |
| V, test-first | A red-phase build log is recorded before implementation. | Planned |
| VI, honest quality | The restart rule never invents success. Uncertain stays visible until the user decides. | Pass |
| Studio 2.0 human control | Approve, retry and resume are user-only, and the contract enforces it. | Pass |

Post-design re-check: unchanged, pass.

## Design

See [contracts/task-lifecycle.md](contracts/task-lifecycle.md) and [data-model.md](data-model.md).

```cpp
namespace mg::orch {
enum class TaskState { Queued, Ready, Running, WaitingApproval, Succeeded, Failed, Cancelled, Interrupted, Uncertain };
inline constexpr std::size_t kTaskStateCount = 9;
const std::array<TaskState, kTaskStateCount>& allTaskStates();
std::string_view taskStateName(TaskState s);
std::optional<TaskState> taskStateFromName(std::string_view name);
bool isFinalTaskState(TaskState s);

enum class TaskActorKind { User, System, Agent };
struct TaskActor { TaskActorKind kind; std::string role; std::string label() const; static TaskActor user(); static TaskActor systemActor(); static TaskActor agent(std::string role); };
Result<TaskActor> parseTaskActor(std::string_view label);    // orch.task.actor_label

struct AllowedTransition { TaskState from, to; std::string_view move; bool user, system, agent; };
const std::vector<AllowedTransition>& taskTransitionTable();  // 23 rows
const AllowedTransition* findTaskTransition(TaskState from, TaskState to);
Status checkTaskTransition(TaskState from, TaskState to, const TaskActor& actor);
Status checkTransitionReason(std::string_view reason);

inline constexpr std::size_t kMaxTransitionReasonBytes = 2000;
struct TaskTransition { ws::TaskId task; std::uint32_t sequence = 0; TaskState from, to; std::string actor, reason; };
Result<TaskTransition> makeTaskTransition(const ws::TaskId& task, std::uint32_t sequence, TaskState from, TaskState to,
                                          const TaskActor& actor, std::string reason);
std::optional<TaskState> restartTarget(TaskState s, bool dispatchMayHaveBeenSent);
Result<TaskState> replayTaskHistory(const ws::TaskId& task, const std::vector<TaskTransition>& history);

std::string_view workspaceStatusOf(TaskState s);
struct WorkspaceStatusMapping { TaskState state; std::string_view reason; };
std::optional<WorkspaceStatusMapping> taskStateFromWorkspaceStatus(std::string_view status);
Json taskTransitionTableToJson();
Json taskTransitionToJson(const TaskTransition& t);
}
```

## Project Structure

```text
include/midigenesis/orchestration/task_lifecycle.h
src/orchestration/task_lifecycle.cpp
tests/unit/test_task_lifecycle.cpp
tests/core_standalone/orchestration_tasks_check.cpp   (registered in tests/CMakeLists.txt as core.orchestration_tasks)
```

## Complexity Tracking

None.
