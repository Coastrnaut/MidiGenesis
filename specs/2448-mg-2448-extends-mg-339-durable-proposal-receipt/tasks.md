# Tasks: Landing report and one-candidate restore (MG-2448)

**Input**: Design documents from `specs/2448-mg-2448-extends-mg-339-durable-proposal-receipt/`
**Tests**: requested by the acceptance (backlog.r8_175.ac01, ac02 with planted faults).

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/2448-mg-2448-extends-mg-339-durable-proposal-receipt/RESUME.md

## Phase 2: Foundational

- [X] T002 Declare `LandingState`, `landingStateName`, `EditLanding`, `RestoredReceipt`, `editLanding`, `restoreReceipt` in include/midigenesis/workspace/receipt_landing.h per contracts/receipt-landing.md
- [X] T003 Shared helpers in src/workspace/receipt_landing.cpp: load attempt, task and candidate ("unknown attempt: ws.landing.not_found"); base assertion ("candidate.baseRevision == task.baseRevision, else ws.landing.base_mismatch"); decode the candidate's proposed envelope from its mg.candidate/1 document with hashes verified

## Phase 3: User Story 1 - did my timed-out edit land (P1)

**Independent test**: backlog.r8_175.ac01 passes; its planted variant fails.

- [X] T004 [US1] `editLanding` in src/workspace/receipt_landing.cpp: refuse a branch other than the base's ("branch must be the base revision's branch, else ws.landing.branch"); head and base score hashes; first-parent walk from the head to the base (exclusive, at most 100000 steps) for the newest scoreHash equal to the proposed score hash; state rule of FR-003; baseIsAncestor; MG-341 outcome name
- [X] T005 [US1] `EditLanding::text()` sentences per contracts/receipt-landing.md in src/workspace/receipt_landing.cpp
- [X] T006 [US1] Check modes `landing` and `landing-planted` (state from the attempt alone) in tests/core_standalone/receipt_landing_check.cpp: uncertain unchanged, uncertain after a manual edit, received waiting, received and approved (landed version named), forged base refused, unknown attempt refused, events unchanged

## Phase 4: User Story 2 - exactly one candidate with its true Original (P1)

**Independent test**: backlog.r8_175.ac02 passes; its planted variant fails.

- [X] T007 [US2] `restoreReceipt` in src/workspace/receipt_landing.cpp: count 0 or 1 via the attempt's candidate; proposed envelope decoded and hashed; Original = `snapshotAt(base)` whose envelope hash equals the stored record's (else ws.landing.original)
- [X] T008 [US2] Check modes `restore` and `restore-planted` (Original from the branch head) in tests/core_standalone/receipt_landing_check.cpp: injected commit failure gives 0 and recovery marks the attempt uncertain; committed receipt, reopened, gives 1 with hashes verified; Original equals the base after two later edits; read-only works

## Phase 5: Polish

- [X] T009 Register backlog.r8_175.ac01, ac01_planted, ac02, ac02_planted in tests/candidate_decisions.cmake; add four rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T010 Build mg_core_tests through the token; run `-R "^(backlog\.r8_175\.|core\.workspace_receipt_standalone$)"`; record in RESUME.md

## Dependencies

T002-T003 first; US1 and US2 share the new source file (sequential); T009-T010 last.

## Parallel example

None: one source file and one test file.

## Implementation strategy

MVP US1, then US2, one build at the end.

## Phase 6: Convergence

- [X] T011 Cover the other-branch refusal (ws.landing.branch) in tests/core_standalone/receipt_landing_check.cpp landing mode per FR-003a (partial)
