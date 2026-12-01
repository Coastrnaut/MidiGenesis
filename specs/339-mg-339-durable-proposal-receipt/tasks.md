---

description: "Task list for MG-339 Durable proposal receipt"
---

# Tasks: MG-339 Durable proposal receipt

**Input**: specs/339-mg-339-durable-proposal-receipt/ (plan.md, spec.md, data-model.md, contracts/request-journal.md)
**Tests**: Requested (test-first; child-process kill required by the acceptance gate).

## Phase 1: Setup

- [X] T001 Register `core.workspace_receipt_standalone` (tests/core_standalone/workspace_receipt_check.cpp), tool `workspace_crash_child` (tests/tools/workspace_crash_child.cpp) and QtTest `test_workspace_crash` (tests/workspace_qt/test_workspace_crash.cpp, depends on the child tool via MG_CRASH_CHILD) in tests/CMakeLists.txt
- [X] T002 Add sources S554 (TerminateProcess) and S555 (QProcess) to the register and research-review inventory; write docs/round3/research/mg-339-durable-proposal-receipt.md

## Phase 2: Foundational

- [X] T003 Declare in include/midigenesis/workspace/store.h: `DispatchState` (dispatch_state IN ('intent','dispatched','completed','failed','uncertain','cancelled')) with names, `Usage` (usage_known = 1 OR all usage NULL; tokens/cost >= 0), `AttemptRecord` (reserved_budget_micros >= 0), reader `attempt`, `attempts(state?, limit)`, `candidateForAttempt`, `proposals(status?, limit)`, transaction `insertAttempt`, `transitionAttempt`, `setTaskStatus`; declare include/midigenesis/workspace/request_journal.h per contract; red stubs

## Phase 3: User Story 1 - An AI result is kept before it is shown (P1) - MVP

**Independent test**: kill after the receipt commit; reopen shows the same candidate hash.

- [X] T004 [P] [US1] tests/core_standalone/workspace_receipt_check.cpp: atomic receipt rows (candidate with attempt, pending proposal, attempt completed with usage, task waiting_review, candidate.received event); exact restore (envelope hash, provenance); refusals (not dispatched, duplicate, invalid envelope, lock violation against the base, oversized provenance/metrics) store nothing; failNextCommitForTest leaves no candidate and the attempt dispatched; recordFailure; unknown usage stays unknown
- [X] T005 [P] [US1] tests/tools/workspace_crash_child.cpp: create workspace + session/task/dispatched attempt on <db>; scenario receipt-after-commit runs recordReceipt and prints `READY ... {"candidate","proposal","candidateHash","envelopeHash","attempt"}`; scenario receipt-before-commit validates/encodes the envelope and prints READY without committing; both then block on stdin
- [X] T006 [P] [US1] tests/workspace_qt/test_workspace_crash.cpp: start the child (QProcess), wait for READY, QProcess::kill (TerminateProcess), reopen with SqliteWorkspaceStore, recover(), assert exact proposal (candidate hash and envelope hash) and integrity
- [X] T007 Red-phase log .autonomy/evidence/MG-339/red-phase.log
- [X] T008 [US1] Implement attempts in MemoryWorkspaceStore (src/workspace/store.cpp; candidate.attempt now checked against attempts) and SQLite adapter (src/workspace_qt/sqlite_store.cpp, bound parameters)
- [X] T009 [US1] Implement RequestJournal::recordReceipt, proposal, availableProposals, recordFailure in src/workspace/request_journal.cpp

## Phase 4: User Story 2 - A lost result is marked uncertain (P1)

**Independent test**: kill before the receipt commit; recovery marks the attempt uncertain; second recovery no-op.

- [X] T010 [P] [US2] Extend tests: core check recovery (dispatched without candidate -> uncertain, task uncertain, event; completed untouched; idempotent; read-only store refused); crash test kill-before-commit (no candidate, recover marks uncertain, second recover empty, no proposals available)
- [X] T011 [US2] Implement RequestJournal::recover in src/workspace/request_journal.cpp

## Phase 5: Polish

- [X] T012 Release build, targeted ctest, core-only build + ctest; logs and README under .autonomy/evidence/MG-339/
- [X] T013 research_check, research_review_check, workspace_access_check

## Dependencies

T003 -> T004..T006 -> T007 -> T008 -> T009 -> T011. US2 tests share files with US1 tests (serial edits).

## Implementation strategy

MVP = US1. Optional real validation (not automated): killing the real studio during a live provider request (no
provider integration exists yet; MG-340/MG-341 and the provider routing features).

## Phase 6: Convergence

- [X] T014 Update the "known divergence until MG-340" note in specs/338-mg-338-atomic-revision-commit/contracts/atomic-commit.md: attempts now exist in both stores (MG-339), so candidates naming an attempt have identical semantics per FR-007 (partial)
