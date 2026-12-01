---

description: "Task list for MG-338 Atomic revision commit"
---

# Tasks: MG-338 Atomic revision commit

**Input**: specs/338-mg-338-atomic-revision-commit/ (plan.md, spec.md, data-model.md, contracts/atomic-commit.md)
**Tests**: Requested (test-first; independent oracle required by the acceptance gate).

## Phase 1: Setup

- [X] T001 Register `core.workspace_atomic_standalone` (tests/core_standalone/workspace_atomic_check.cpp, mg_core only), QtTest `test_workspace_atomic` (tests/workspace_qt/test_workspace_atomic.cpp), tool `workspace_fault_fixture` (tests/tools/workspace_fault_fixture.cpp) and `governance.workspace_fault_oracle` (tests/scripts/test_workspace_fault_oracle.py) in tests/CMakeLists.txt
- [X] T002 Add source S553 (SQLite "How SQLite Is Tested", sections 3.2/3.3) to docs/research/sources.json, source-register.md and research-review.md inventory; write docs/round3/research/mg-338-atomic-revision-commit.md

## Phase 2: Foundational

- [X] T003 Declare records and port methods in include/midigenesis/workspace/store.h per contracts/atomic-commit.md with schema spellings: mode IN ('guided','collaborative','autonomous'); session status IN ('active','paused','completed','cancelled','interrupted'); task status IN ('queued','running','waiting_review','approved','rejected','failed','interrupted','uncertain','cancelled','skipped'); validation IN ('valid','invalid'); proposal status IN ('pending','approved','rejected','stale','superseded'); decision kind IN ('approve','reject','revise','promote','restore','merge','lock','detach_plan'); `DecisionInput`/`CommitResult::decision` in service.h; `StatementPhase` in sqlite_store.h; red-phase stubs that compile

## Phase 3: User Story 1 - Approving a proposal is all or nothing (P1) - MVP

**Independent test**: fault at every statement, both phases; oracle classifies every file as before or after.

- [X] T004 [P] [US1] Fixture tests/tools/workspace_fault_fixture.cpp: deterministic IdGenerator (counter clock + LCG random) and service clock; setup (create, one manual edit, session/task/candidate/proposal through the store port); approval commit with attached plan (orch::wb::loadPlan) and approve decision; baseline, clean (observing hook, statement list) and k x {before, after} runs; one JSON line output
- [X] T005 [P] [US1] Oracle tests/scripts/test_workspace_fault_oracle.py: canonical per-table digest excluding `*_at` columns and `durability.verified` events; every faulted file equals before or after; before-phase faults all before; success implies after; only after-phase COMMIT may be after-with-failure; integrity_check and foreign_key_check on all files; required tables written by the clean run (blobs plan/score/envelope, revisions, revision_parents, branches head, decisions, proposals approved, events)
- [X] T006 [P] [US1] tests/workspace_qt/test_workspace_atomic.cpp: on SQLite files, decision trail rows after an approval; fault before COMMIT and after the decision insert leave no decision, no revision, proposal pending, head unchanged
- [X] T007 Red-phase build and test log in .autonomy/evidence/MG-338/red-phase.log
- [X] T008 [US1] Implement StatementPhase hook calls (before and after successful execution) in src/workspace_qt/sqlite_store.cpp; filter phase Before in tests/workspace_qt/test_workspace_durability.cpp counters
- [X] T009 [US1] Implement the new records in the SQLite adapter (insert/read with bound parameters, conditional proposal status update) in src/workspace_qt/sqlite_store.cpp
- [X] T010 [US1] Implement decision handling in WorkspaceService::commit/prepare (src/workspace/service.cpp): validate, insert decision, set proposal approved, event payload `decision`, CommitResult::decision

## Phase 4: User Story 2 - Decisions travel with every recorded choice (P1)

**Independent test**: memory store core check of rules and permissions.

- [X] T011 [P] [US2] tests/core_standalone/workspace_atomic_check.cpp: decision stored with base/result/actor; reject refused (ws.service.decision); proposal on non-approve or on manual_edit refused; missing/non-pending proposal refused (ws.service.proposal) with nothing stored; agent approve refused (ws.service.not_permitted); rationale > 2000 bytes refused; stale token with decision refused; failNextCommitForTest leaves no decision; commit without decision unchanged
- [X] T012 [US2] Implement the new records in MemoryWorkspaceStore (src/workspace/store.cpp) with the same referential checks as the schema (session->branch, task->session/revision, candidate->task/revision/blobs, proposal->candidate, decision->proposal/revisions)

## Phase 5: Polish

- [X] T013 Release build, targeted ctest (`workspace`), core-only build + core ctest; logs under .autonomy/evidence/MG-338/
- [X] T014 python -I scripts/research_check.py and research_review_check.py; workspace_access_check (no concatenated SQL)

## Dependencies

T003 before all tests; T004-T006, T011 in parallel; T007 before T008-T012; US2 shares service.cpp with US1 (serial).

## Implementation strategy

MVP = US1 matrix. Optional real validation (not automated): pulling power during a commit on real hardware is not
performed and not claimed.

## Phase 6: Convergence

- [X] T015 Record in contracts/atomic-commit.md that the memory store refuses candidates naming an attempt until attempt records exist (MG-340) while the SQLite adapter checks the attempts foreign key, so FR-006 "identical semantics" holds only for attempt-free candidates in this feature per FR-006 (partial)
