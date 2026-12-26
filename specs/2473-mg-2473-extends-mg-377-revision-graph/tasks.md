# Tasks: MG-2473 Revision graph residuals

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/residual-proofs.md, quickstart.md
**Tests**: required. Qt-free, in-memory, no provider.

Feature regex: `^backlog\.mg2473\.ac0[1-3]$`
Regression regex: `^core\.workspace_revision_graph_standalone$|^backlog\.cap_0223\.ac04_comp_takes_then_accept$|^core\.orchestration_tasks$`
Planted: `planted-earlier-rival` (ac01), `planted-changed-content` (ac02), `planted-missing-base` (ac03).

## Phase 1: Setup

- [X] T001 (built, g7-build7.log; the three modes print OK, g7-final-2.log) Create tests/core_standalone/revision_graph_residuals_check.cpp with `mg_test_main.h`, a CHECK macro as in tests/core_standalone/take_comp_check.cpp:14, a mode switch on argv[1] (`ac01`, `ac02`, `ac03`) and the final line `revision_graph_residuals_check: OK`
- [X] T002 (backlog.mg2473.ac01..ac03 ran and passed, g7-final-2.log) Register in tests/workspace_versions.cmake after the MG-377 block: `mg_test_program(mg_core_tests revision_graph_residuals_check core_standalone/revision_graph_residuals_check.cpp)`, link mg_core, `mg_apply_flags`, and `add_test(NAME backlog.mg2473.ac0N COMMAND mg_core_tests revision_graph_residuals_check ac0N)` for N = 1..3 with PASS_REGULAR_EXPRESSION "revision_graph_residuals_check: OK" and TIMEOUT 300

## Phase 2: User Story 1 - merge base chosen the same way every time (P1)

- [X] T003 [US1] (backlog.mg2473.ac01 passed, g7-final-2.log) Mode ac01: build records r1..h7 with `RevisionGraph::fromRecords` (research.md R1: m4 parents (r2, r3), m5 parents (r3, r2), h6 on m4, h7 on m5, branches main = h6 and alt = h7); compute the rival set in the test (common ancestors via `isAncestor`, minus those that are an ancestor of another common ancestor) and require it to be {r2, r3}; require `nearestCommonAncestor(h6, h7) == nearestCommonAncestor(h7, h6) == r3`; control: a fork r1 -> a, r1 -> b gives r1; `check()` reports no findings on both record sets
- [X] T004 [US1] (backlog.mg2473.ac01 passed with the in-test rival, g7-final-2.log) Planted `planted-earlier-rival` in ac01: a test-side rule returning the lowest-sequence rival (r2) is compared with the product's answer and must differ

## Phase 3: User Story 2 - auditioned comp becomes an ordinary, rebuildable version (P1)

- [X] T005 [US2] (backlog.mg2473.ac02 passed, g7-final-2.log) Mode ac02: a `MemoryWorkspaceStore` song with 3 versions on main and two draft branches (take setup as take_comp_check.cpp); copy the 3 `RevisionRecord`s from `svc.graph()`; start a `TakeComp`, refuse accept before audition (`ws.comp.not_auditioned`), audition through `transport::TransportState`, accept; then the graph's main chain has one new node whose `parents[0]` is the start head, the copied records are field-equal (id, sequence, parents, hashes), and `verifyGraph(true)` is ok with `contentChecked` and node count = previous + 1
- [X] T006 [US2] (backlog.mg2473.ac02 passed with the corrupted blob found, g7-final-2.log) Planted `planted-changed-content` in ac02: `store.corruptBlobForTest(<RevisionRecord::envelopeHash of the second version>, "x")` (store.h:64, 616; if
  that blob is shared with another version, use the first version whose envelope hash is unique); `verifyGraph(true)` must report `ws.graph.content` with that revision as subject; restore nothing (the store is discarded)

## Phase 4: User Story 3 - a session's plan and restart agree with the history (P2)

- [X] T007 [US3] (backlog.mg2473.ac03 passed, g7-final-2.log) Mode ac03: on a song with 3 versions, `orch::SessionService svc(store)` creates a session on main with a 3-task plan (as orchestration_tasks_check.cpp:56); move two tasks to running, `markDispatchIntent` on the first; copy the graph's records; a second `SessionService` on the same store runs `recoverAfterRestart`; require the first task uncertain and the second interrupted, graph records equal to the copy, every task's `baseRevision` present in `svc.graph()`; no provider object is created anywhere in the program
- [X] T008 [US3] (backlog.mg2473.ac03 passed with the missing base flagged, g7-final-2.log) Planted `planted-missing-base` in ac03: a copy of one TaskRecord with `baseRevision` set to an id not in the graph must be flagged by the same membership function

## Phase 5: Polish

- [X] T009 (feature tests passed, g7-final-2.log; core.workspace_revision_graph_standalone, backlog.cap_0223.ac04_comp_takes_then_accept and core.orchestration_tasks passed, g7-regress.log; each of the three plants turned its mode red, g7-plants.tsv) Run the feature and regression regexes through the test pool (quickstart.md)

## Dependencies

T001 -> T002; T003 -> T004; T005 -> T006; T007 -> T008; the three stories are independent after T001; T009 last.

## Parallel

T003, T005 and T007 are separate functions in one file (one author at a time).

## Strategy

MVP = US1 (pure graph). About 2.5 h; split if over 3 h: ac01 alone, then ac02 + ac03.

## Phase 6: Convergence

- [X] T010 (moved to MG-4752 by the lead, 2026-12-25: the library-only spec of this feature is accepted, FR-006; nothing was built here) Reach TakeComp::start/accept (src/workspace/take_comp.cpp:13, :75) from a product entry point (a studio window take-comp action or a studio command) with a registered tier_gate test through it, or record that MG-1611 has no product caller yet and that FR-003 is core-proven only, per FR-003 (partial)

## Gate 4c review (2026-12-25)

- T010 (closed later the same day by the lead's decision): TakeComp::start/accept has no product entry point here; its caller is MG-4752, and FR-003 of this feature is proven in the core only.
