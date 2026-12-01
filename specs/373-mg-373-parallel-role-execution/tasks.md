# Tasks: MG-373 Parallel role execution

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/parallel-roles.md, quickstart.md
**Tests**: required (test-first; acceptance is deterministic ordering, overlap/conflict, shared budgets, tool-loop turns).

## Phase 1: Setup

- [X] T001 Register `core.parallel_roles_standalone` (tests/CMakeLists.txt, links mg_core, every preset); sources are globbed (src/orchestration/*.cpp)
- [X] T002 Header include/midigenesis/orchestration/parallel_roles.h exactly as in contracts/parallel-roles.md, with a red-phase stub src/orchestration/parallel_roles.cpp

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/parallel_roles_check.cpp: fixture workspace with a 4-track, 8-bar song, a plan (`planSongDag`-independent keys built with TaskGraph::addTask), one durable task row per job; job factories returning MG-362 role result JSON (adds on given track/bar, findings); a delay injector
- [X] T004 Build and record the red phase in .autonomy/evidence/MG-373/red-phase.log

## Phase 3: User Story 1 - independent roles, single writer (P1)

- [X] T005 [US1] Implement batch validation (`orch.parallel.workers` 1..16, `orch.parallel.duplicate`, `orch.parallel.unknown_key`, `orch.parallel.dependent` via TaskGraph::independent) before any work
- [X] T006 [US1] Implement the worker pool (atomic index, per-job copy of the immutable base score, ingestRoleResultJson, exceptions -> failed `orch.parallel.exception`)
- [X] T007 [US1] Implement the single writer in batch order: analysis findings; overlap check (overlapCells, whole footprints); storeIngestedCandidate for merged and conflict results; cumulative checkNotePatch; saveCandidate of the merged draft (stem `parallel/<first key>`, role `lead`) only when main head == base token, else baseMoved
- [X] T008 [US1] Implement BatchReport::digest (SHA-256 of canonical JSON of deterministic fields)
- [X] T009 [US1] Tests: disjoint batch merged in order; overlap -> conflict with cells and earlier key (cell, track property and whole-song cases); dependent and duplicate refused before any job runs; analysis findings only; quarantined result never merged; main token unchanged; determinism over workers 1/2/8 with random delays (10 runs, equal digests); manual edit during batch -> baseMoved, no merged draft; empty batch -> empty report and no writes; 10 jobs on 2 workers all complete

## Phase 4: User Story 2 - shared budget (P1)

- [X] T010 [US2] Implement SharedBudget (mutex; calls/tokens/time; cancel; settle) and SharedBudgetProvider (`budget.shared_exhausted`, inner not called)
- [X] T011 [US2] Tests: maxCalls 1/2/5 with four workers each wanting 3 calls -> total sends == min(limit, 12) and refused jobs budget_exhausted; token limit never exceeded (observed max of tokens+reserved); expired wall time refuses; cancel refuses and finished results stay; MG-485 durable ledger with maxRequests 5 and four threads through PersistentBudgetProvider -> exactly 5 sends

## Phase 5: User Story 3 - tool-loop turns (P1)

- [X] T012 [US3] Tests: a scripted tool-using mock (2 tool_use turns then end_turn) run by runToolLoop through SharedBudgetProvider charges exactly 3 calls and the reported tokens of all turns; with 2 calls left it stops after 2 (`budget.shared_exhausted`); two tool-using roles in parallel with limit 4 -> at most 4 sends

## Phase 6: Polish

- [X] T013 [P] Research note docs/round3/research/mg-373-parallel-role-execution.md, source S743 in the register, Markdown register and research-review inventory
- [X] T014 Release build + targeted ctest (`parallel_roles|candidate_store|result_ingestion|orchestration_tasks`), Qt-free core build + ctest; logs in .autonomy/evidence/MG-373/
- [X] T015 Commit the feature set

## Dependencies

Setup -> Foundational -> US1 -> US2 (budget used by jobs) -> US3 -> Polish.

## Implementation strategy

MVP = US1 (deterministic single-writer merge). US2/US3 complete the amended budget acceptance.

## Phase 7: Convergence

- [X] T016 Load the merged draft (ws::loadStoredCandidate) in tests/core_standalone/parallel_roles_check.cpp and assert it equals the base plus exactly the four merged notes, without the conflicting result per US1/AC1, FR-006 (partial)
- [X] T017 Expose the overlap rule as orch::footprintsOverlap in include/midigenesis/orchestration/parallel_roles.h and test same cell, other track, track property, chord bar, plan path and whole-song footprints per FR-005 (partial)
