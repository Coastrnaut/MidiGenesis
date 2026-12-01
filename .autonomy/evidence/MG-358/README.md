# MG-358 Task DAG - evidence

Worktree agent run, 2026-11-30, on top of MG-357.

## Logs

| File | What it shows |
|---|---|
| `red-phase-build.log` | `test_task_dag` failed to link (LNK2019 on `planSongDag`, `TaskGraph`, `validateRegion`, ...). The header and tests existed; `src/orchestration/task_dag.cpp` did not. |
| `configure.log`, `build-release.log` | Full Release build (/W4 /WX), no compiler warnings. Debug is not built in the worktree (lead rule). |
| `ctest-release-targeted.log` | 84/84 passed: `test_task_dag`, `test_task_lifecycle`, every `core.*` check, the `test_orch*` suites and `test_role_routing`. |
| `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log` | Qt-free core preset: 252/252 passed, including `core.orchestration_tasks` with a DAG smoke check. |

## What is tested

- **Kinds**: the kind-to-role mapping, checked against the 20 built-in role profiles.
- **Regions**: validation and overlap.
- **Plan keys**: key validation.
- **Default plan**:
  - The default plan has 4 + 4N tasks for N = 0, 1, 3 and 8.
  - Every edge in it is justified by the precedence table and region overlap, and no edge is missing.
- **Refusals**: overlapping sections, invalid sections and more than 64 sections.
- **Cycles**:
  - Self, two-step, three-step and 100-node chains are refused, and each refusal names the path (`c -> a -> b -> c`).
  - The graph is unchanged after a refusal.
  - Reversing any plan edge is refused.
- **Edges and JSON**: duplicate edges are idempotent. A JSON round trip preserves the graph, a stored cycle is refused on load, and malformed JSON is refused.
- **Readiness**: a full stage-by-stage simulation, and blockers reported for failed, waiting-approval, uncertain, cancelled, running and interrupted prerequisites.
- **Independence**: checked against a brute-force reachability oracle on all 256 pairs of the 3-section plan.
- **Topological order**: deterministic.

## Limits

- No persistence. MG-359 stores tasks and edges.
- Re-planning or removing tasks is out of scope.
