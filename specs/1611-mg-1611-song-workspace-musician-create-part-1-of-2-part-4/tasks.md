# Tasks: Comp parts from several draft takes

**Input**: [spec.md](spec.md), [plan.md](plan.md), contracts/

**Tests**: the ledger acceptance test is required (FR traceability).

## Phase 1: Setup

- [ ] T001 Register `backlog.cap_0223.ac04_comp_takes_then_accept` (program `take_comp_check`, pass text `take_comp_check: OK`) in tests/workspace_alternatives.cmake

## Phase 2: Foundational

- [ ] T002 Declare TakeComp and CompPick (take index, track id, startBar >= 0, bars 1..1024; 2..8 takes) in include/midigenesis/workspace/take_comp.h

## Phase 3: User Story 1 - Comp the best parts (P1)

- [ ] T003 [US1] Implement TakeComp::start (ws.comp.takes, ws.comp.take) and pick (ws.comp.track, ws.comp.range; locked comp notes stay; new note ids) in src/workspace/take_comp.cpp
- [ ] T004 [US1] Implement edit, contentKey (contentHash of the score JSON), audition (transport claim CandidateAudition + play, key recorded) and accept (ws.comp.not_auditioned, ws.comp.noop, ws.bridge.branch, one manual_edit with the start token) in src/workspace/take_comp.cpp
- [ ] T005 [P] [US1] Write tests/core_standalone/take_comp_check.cpp part 1: three planted takes, picks from takes 1/3 and 2, an edit, audition, accept; the pick list names take, track and bars; the stored version equals the comp with the edit; exactly one version

## Phase 4: User Story 2 - Nothing is lost or written early (P1)

- [ ] T006 [US2] Extend tests/core_standalone/take_comp_check.cpp: no writes before accept; accept refused before audition and after a later edit; stale head refused and the comp kept; start refusals; other-branch bridge refused

## Phase 5: Polish

- [ ] T007 Build agent-ninja-release and run the feature test

## Dependencies

Setup -> Foundational -> US1 -> US2 -> Polish. Test tasks marked [P] can be written beside the implementation tasks of
the same story (different file).

## Implementation Strategy

MVP is User Story 1; User Story 2 adds the refusal and nothing-written checks to the same test.
