# Tasks: MG-556 Collaborative workflow

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/collaborative-journey.md](contracts/collaborative-journey.md)
**Tests**: required (constitution V, test-first).

## Phase 1: Setup

- [X] T001 Research note docs/round3/research/collaborative-workflow.md (reused sources S310, S680; no new source)

## Phase 2: Foundational (tests first)

- [X] T002 Register usability.collaborative_record (--require collaborative, acceptance draft_persists=met and main_protected=met), add `collaborative` to the smoke list and journeys_collaborative.cpp to the harness sources in tests/usability.cmake; red phase (.autonomy/evidence/MG-556/red-phase.log)
- [X] T003 Move the inbox helpers (inbox panel lookup, row selection, decide) into tests/tools/task_harness/journey_helpers.h and use them from journeys_guided.cpp (no behaviour change)

## Phase 3: User Story 1 - milestones with partial approval (P1)

- [X] T004 [US1] tests/tools/task_harness/journeys_collaborative.cpp: setup (song on main, draft-1, collaborative session), plan approval, Run policy tab (Collaborative, Suggest milestones, Apply), MOCK agent for milestone 1, approve milestone 1, MOCK agent for milestone 2 (bass candidates staged on the draft), main and draft oracles after every step

## Phase 4: User Story 2 - the draft persists (P1)

- [X] T005 [US2] Ctrl+Q, reopen, draft head and stagings compared with the values before closing, approve milestone 2, later milestones unapproved; acceptance records; register the journey in harness.h and main.cpp

## Phase 5: Polish

- [X] T006 Timed Release record (3 runs, benchmark check first): .autonomy/evidence/MG-556/collaborative.json + log
- [X] T007 docs/round3/evaluation/task-success.md MG-556 section
- [X] T008 Release build -j 6, ctest usability.* and governance/docs/policy -j 6; .autonomy/evidence/MG-556/verification.log

## Dependencies

T002-T003 before T004; T004 before T005; T005 before T006.
