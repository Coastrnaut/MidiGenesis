# Tasks: A new draft and its first version are always written together (MG-4256, first part)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/places.md, quickstart.md
**Tests**: required. A box is ticked only from a named log.

## Phase 1: Setup

- [ ] T001 Register `backlog.mg_4256.draft_in_one_step`, `backlog.mg_4256.branch_places` and its two planted forms in tests/merge_faults_r7.cmake

## Phase 2: Foundational

- [ ] T002 Add `commitSequenceOnNewBranch` to include/midigenesis/workspace/service.h and src/workspace/service.cpp: one transaction for the branch, its event and every version

## Phase 3: User Story 1 - A register fix that fails leaves nothing behind (P1)

**Independent test**: counts of drafts and events in tests/core_standalone/mg4256_draft_in_one_step_check.cpp

- [ ] T003 [US1] Write the cases in tests/core_standalone/mg4256_draft_in_one_step_check.cpp: a refused plan name, a stale token, a failed store for one version and for two, a good plan with locks (two versions), a good register fix with the authors of today
- [ ] T004 [US1] Add `newDraft` to include/midigenesis/workspace/plan_bridge.h and use it in src/workspace/plan_bridge.cpp
- [ ] T005 [US1] Pass the free draft name in src/orchestration/register_fix.cpp instead of creating the branch first

## Phase 4: User Story 3 - A paid run has its place before it sends (P1)

**Independent test**: what a stand-in transport sees in the store

- [ ] T006 [US3] Write the case in tests/core_standalone/mg4256_draft_in_one_step_check.cpp: at the call the run's draft and the record of the send are stored; a store that fails refuses the run

## Phase 5: User Story 2 - An import with a recovery journal is whole (P2)

**Independent test**: a store that fails on the recovered draft

- [ ] T007 [US2] Write the good and the failed import in tests/core_standalone/mg4256_draft_in_one_step_check.cpp
- [ ] T008 [US2] Store the recovered draft with its version in src/workspace/legacy_import.cpp

## Phase 6: User Story 4 - A new two-step place is noticed (P2)

**Independent test**: `backlog.mg_4256.branch_places` and its planted form

- [ ] T009 [US4] Write tests/core_standalone/mg4256/branch_places.cmake after contracts/places.md, with the order in the song command and one planted run for each of the two faults

## Phase 7: Polish

- [ ] T010 See each planted fault red, one build each: the register fix and the import in two steps, and the run's draft after the send
- [ ] T011 Run `mg4256|mg_4256|mg4109|stage_register_fix|legacy_import|local_share` and note the log in plan.md "Results"

## Dependencies

T001 and T002 first. T004 needs T002, T005 needs T004. The stories are otherwise independent; T009 can run beside any of them.

## Implementation strategy

User stories 1 and 3 protect the person's list of drafts and money; they come first.
