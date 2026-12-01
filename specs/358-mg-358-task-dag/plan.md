# Implementation Plan: MG-358 Task DAG

**Branch**: worktree branch (spec dir `358-mg-358-task-dag`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

The Qt-free plan graph lives in `include/midigenesis/orchestration/task_dag.h` and `src/orchestration/task_dag.cpp` (mg_core). It provides:

- **Task kinds**: each kind maps to one of the 20 role profiles and has a precedence table.
- **Regions**: song-wide or a section bar range, with an overlap test.
- **`TaskGraph`**: an acyclic plan keyed by stable plan keys. Adding an edge that would close a cycle is refused with the cycle path. It provides a deterministic topological order, reachability and independence, and JSON export/import. Import validates the data and reports any cycle.
- **`readyTasks`**: computes the ready set over MG-357 `TaskState`s.
- **`planSongDag`**: the default song plan.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX (`static_assert` for constants).
**Primary Dependencies**: mg_core: `core/json.h`, `core/result.h`, `orchestration/task_lifecycle.h` (MG-357) and `orchestration/role.h`.
**Storage**: none. MG-359 maps plan keys to `tsk_` ids and stores the edges in `task_dependencies`.
**Testing**:
- `tests/unit/test_task_dag.cpp` (QtTest): cycles, prerequisites, independence against a brute-force oracle, plan shapes for N = 0, 1, 3 and 8, and a full ready-set simulation.
- `tests/core_standalone/orchestration_tasks_check.cpp`: extended with a DAG smoke test.

**Constraints**: deterministic, pure, bounded (512 tasks, 64 prerequisites per task, 64 sections).
**Scale/Scope**: plans of at most 512 tasks. Reachability uses a DFS of O(V+E) per query, which is negligible at this size.

## Constitution Check

| Principle | How the plan meets it | Result |
|---|---|---|
| II | Deterministic core, no I/O | Pass |
| V | Red-phase build log first | Planned |
| VI | Readiness uses only succeeded prerequisites, so there is no invented progress | Pass |
| Studio 2.0 "durable task DAG" | The graph is the plan that MG-359 persists | Pass |

Post-design re-check: pass.

## Design

See [contracts/task-dag.md](contracts/task-dag.md).

```cpp
namespace mg::orch {
enum class TaskKind { Form, Harmony, Motif, Bass, Rhythm, Orchestration, Expression, Review };
inline constexpr std::size_t kTaskKindCount = 8, kMaxPlannedTasks = 512, kMaxPrerequisites = 64, kMaxPlanSections = 64;
inline constexpr int kMaxPlanBar = 100000;
const std::array<TaskKind, kTaskKindCount>& allTaskKinds();
std::string_view taskKindName(TaskKind k);  std::optional<TaskKind> taskKindFromName(std::string_view);
std::string_view roleForTaskKind(TaskKind k);
const std::vector<TaskKind>& prerequisiteKinds(TaskKind k);

struct TaskRegion { bool song = true; std::string label; int fromBar = 0, toBar = 0;
  static TaskRegion wholeSong(); static TaskRegion section(std::string label, int fromBar, int toBar);
  bool overlaps(const TaskRegion& o) const; bool operator==(const TaskRegion&) const = default; };
Status validateRegion(const TaskRegion& r);            // orch.dag.region
bool isValidPlanKey(std::string_view key);

struct PlannedTask { std::string key; TaskKind kind; TaskRegion region; std::string role; std::vector<std::string> prerequisites; };

class TaskGraph {
public:
  Status addTask(PlannedTask t);                                     // orch.dag.{key,duplicate,unknown,self,limit,region,role}
  Status addDependency(std::string_view task, std::string_view dependsOn);  // orch.dag.{unknown,self,limit,cycle}
  const std::vector<PlannedTask>& tasks() const; const PlannedTask* find(std::string_view key) const;
  std::vector<std::string> topologicalOrder() const;                 // stable: insertion order among available tasks
  bool dependsOn(std::string_view task, std::string_view ancestor) const;   // transitive
  bool independent(std::string_view a, std::string_view b) const;
  std::size_t edgeCount() const;
  Json toJson() const; static Result<TaskGraph> fromJson(const Json& j);   // orch.dag.json + every add error, orch.dag.cycle
};
struct BlockedTask { std::string key; std::vector<std::string> blockedBy; };
struct ReadyReport { std::vector<std::string> ready; std::vector<BlockedTask> blocked; };
ReadyReport readyTasks(const TaskGraph& g, const std::map<std::string, TaskState, std::less<>>& states);  // missing = queued
struct SongSection { std::string label; int fromBar = 1, toBar = 1; };
Result<TaskGraph> planSongDag(const std::vector<SongSection>& sections);
}
```

`fromJson` loads the tasks first, then adds the edges with the cycle check. A stored cycle is therefore reported with `orch.dag.cycle` and a deterministic path, because edges are added in stored order.

## Project Structure

```text
include/midigenesis/orchestration/task_dag.h
src/orchestration/task_dag.cpp
tests/unit/test_task_dag.cpp
tests/core_standalone/orchestration_tasks_check.cpp (extended)
```

## Complexity Tracking

None.
