# Tasks: MG-358 Task DAG

**Input**: Design documents in `specs/358-mg-358-task-dag/`.
**Tests**: Requested. Acceptance requires cycle detection, prerequisite tests and independent-task tests, and the constitution makes tests come first (V).

## Phase 1: Setup

- [ ] T001 Declare the contract in include/midigenesis/orchestration/task_dag.h, using the API from plan.md. Do not implement it yet.

## Phase 2: Tests first (red phase)

- [ ] T002 [P] Write tests/unit/test_task_dag.cpp, a QtTest suite that covers US1–US3 (T004, T006, T008).
- [ ] T003 [P] Extend tests/core_standalone/orchestration_tasks_check.cpp with a DAG smoke test: the 3-section plan has 16 tasks, a cycle edge is refused, and the first ready task is form@song.
- [ ] T003a Build Release and record the expected link/compile failure in .autonomy/evidence/MG-358/red-phase-build.log.

## Phase 3: User Story 1 - Song plan (P1)

- [ ] T004 [US1] Test kinds and roles against FR-002. Test region validation (bars 1..100000, from ≤ to, label 1..64 bytes) and overlap. Test plan-key validation `[a-z0-9][a-z0-9_.:@-]{0,95}`. Test `planSongDag` for N = 0, 1, 3 and 8: 4 + 4N tasks, and every edge is justified by the precedence table and region overlap, with no extra or missing edges. Test that overlapping sections, zero-length sections and more than 64 sections are refused.
- [ ] T005 [US1] Implement kinds, regions, `addTask`, `planSongDag` and JSON in src/orchestration/task_dag.cpp.

## Phase 4: User Story 2 - Cycles refused (P1)

- [ ] T006 [US2] Test cycle refusals:
  - Self edges are refused.
  - Two-cycles, three-cycles and long chains are refused with `orch.dag.cycle`, and the error names the path.
  - The graph is unchanged after a refusal, so the edge count and JSON are identical.
  - Duplicate edges are idempotent.
  - `fromJson` with a stored cycle is refused with `orch.dag.cycle`.
  - `fromJson` with unknown or malformed data is refused.
- [ ] T007 [US2] Implement `addDependency`, which checks reachability and finds the path. Implement `topologicalOrder` with Kahn's algorithm, breaking ties by insertion order. Implement `fromJson`.

## Phase 5: User Story 3 - Ready and independent (P1)

- [ ] T008 [US3] Test `readyTasks`:
  - Initially only form@song is ready.
  - Simulate the whole plan stage by stage, checking the expected ready set at every step.
  - Prerequisites that are failed, waiting approval, uncertain or cancelled block their tasks, and each blocked task lists its blockers.
  - Test `independent` against a brute-force reachability oracle on every pair in the 3-section plan.
- [ ] T009 [US3] Implement `dependsOn`, `independent` and `readyTasks`.

## Phase 6: Polish

- [ ] T010 Build Release (-j 16) and run ctest with `-R "test_task_dag|test_task_lifecycle|core.orchestration_tasks"`. Build the Qt-free core preset and run its check. Save the logs to .autonomy/evidence/MG-358/.
- [ ] T011 Write .autonomy/evidence/MG-358/README.md.

## Dependencies

- T001 must come before T002 and T003.
- T002 and T003 must come before T003a.
- After that, US1 comes before US2 and US3, because they share the graph.

## Parallel example

T002 and T003 touch different files, so they can run in parallel.

## Strategy

The MVP is US1 + US2 (plan and cycle safety). US3 builds on the same graph.
