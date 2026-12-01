# Tasks: MG-476 Stage history

**Input**: spec.md, plan.md, data-model.md, contracts/stage-history.md, research.md
**Tests**: required (test-first, red-phase log in .autonomy/evidence/MG-476/).

## Phase 1: Setup

- [X] T001 Register `core.stage_history` (stage_history_check, mg_core only) in tests/agent_insight.cmake
- [X] T002 [P] Register source S855 and write docs/round3/research/mg-476-stage-history.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/stage_history.h with failing stubs in src/orchestration/stage_history.cpp and a stub src/gui/stage_history_panel.{h,cpp}
- [X] T004 Write tests/core_standalone/stage_history_check.cpp (entry oracle, stage rows, reopen identity, no inferred completions, NFR-002 timing smoke) and tests/gui/test_stage_history_panel.cpp; record the red phase in .autonomy/evidence/MG-476/

## Phase 3: User Story 1 - How the session progressed (P1)

- [X] T005 [US1] Implement stage rows from session.stage events only (statuses "completed | current | skipped | not reached", started and completed time and actor; done completed by a session.status move to completed) in src/orchestration/stage_history.cpp (FR-001)

## Phase 4: User Story 2 - Checkpoints and decisions (P1)

- [X] T006 [US2] Implement timeline entries from session-subject events (created, stage, mode, status, decision via modeDecisionFromJson, other kinds by name) and checkpoint.created events of the session's branch since creation, merged by time with stored order on ties (FR-002, FR-003)

## Phase 5: User Story 3 - Same history after reopening, never invented (P1)

- [X] T007 [US3] Deterministic text() with ws::formatUtc times; malformed events as notes (FR-004, FR-005)
- [X] T008 [US3] Implement src/gui/stage_history_panel.{h,cpp}: stages table, timeline table, full text, status (FR-006)

## Phase 6: Polish

- [X] T009 [P] Capability map rows in docs/round3/ux/capability-map.md
- [X] T010 Release build, targeted ctest (stage history, panel, session service, guided mode, checkpoint and pause/resume regressions), core-only Release build/ctest, research and ux checks; logs and README in .autonomy/evidence/MG-476/

## Dependencies

T001, T003 -> T004 -> US1 -> US2 -> US3 -> polish. T002 and T009 are independent.

## Optional real validation (not automated, not claimed)

Review the stage history of a real session reopened days later on the owner's machine (owner walkthrough; not done here).
