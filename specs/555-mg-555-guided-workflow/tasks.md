# Tasks: MG-555 Guided workflow

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/guided-journey.md](contracts/guided-journey.md)
**Tests**: required (constitution V, test-first).

## Phase 1: Setup

- [X] T001 Research note docs/round3/research/guided-workflow.md (reused sources S680, S310; no new source)

## Phase 2: Foundational (tests first)

- [X] T002 Register usability.guided_record in tests/usability.cmake (--require guided, acceptance main_only_when_authorized=met and decisions_saved=met), add `guided` to the smoke list and journeys_guided.cpp to the harness sources; red phase: record check and the current harness both refuse (.autonomy/evidence/MG-555/red-phase.log)

## Phase 3: User Story 1 - approvals and rejection (P1)

- [X] T003 [US1] tests/tools/task_harness/journeys_guided.cpp: setup (mode fixture song on main, guided session with the fixture plan), Approvals tab helper (pointer or Ctrl+Tab), plan approval, MOCK agent step ("MOCK agent (scripted, no provider)", method mock, zero interactions), Refresh, reject candidate 2, with main-head oracles after every step

## Phase 4: User Story 2 - resume (P1)

- [X] T004 [US2] Ctrl+Q, reopen, Approvals tab again, approve candidate 1, attempt to approve stale candidate 3 (refused_expected), reject it; decisions read from the store equal "plan:approve:user, patch:reject:user, patch:approve:user, patch:reject:user"; acceptance records; register the journey in harness.h and main.cpp

## Phase 5: Polish

- [X] T005 Timed Release record (3 runs, benchmark check first): .autonomy/evidence/MG-555/guided.json + log
- [X] T006 docs/round3/evaluation/task-success.md MG-555 section (MOCK labelling, observations)
- [X] T007 Release build -j 6, ctest usability.* and governance/docs/policy -j 6; .autonomy/evidence/MG-555/verification.log

## Dependencies

T002 before T003; T003 before T004; T004 before T005.

## Phase 6: Convergence

- [X] T008 Report whether the studio's own song view shows main's song after the candidate approval (observation in the main_only_when_authorized evidence, not an acceptance condition) per plan: Design "observation of the studio's displayed head" (missing)
- [X] T009 Write .autonomy/evidence/MG-555/verification.log per T007 (partial)
