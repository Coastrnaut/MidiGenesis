# Tasks: Restore works for every rejection

**Input**: Design documents from `/specs/2900-mg-2900-additions-mg-509-pcps/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/rejection-records.md

**Tests**: required by the acceptance; each has a planted fault as a patch outside the repository. A task is ticked only from a build or test log.

## Phase 1: Setup

- [ ] T001 Register `core.rejection_sources` (tests/core_standalone/rejection_sources_check.cpp) in tests/candidate_decisions.cmake; the window test is found by its name in tests/gui

## Phase 2: Foundational

- [ ] T002 Add the reader of all five forms, with the order rules of data-model.md, in include/midigenesis/workspace/storage_budget.h and src/workspace/storage_budget.cpp; the promotion check, the list of rejected versions and the clean-up's mark use it
- [ ] T003 Make the dispositions from the reader in src/orchestration/candidates/candidate_rejection.cpp, and offer the shared record for an open transaction (include/midigenesis/orchestration/candidate_rejection.h)

## Phase 3: User Story 1 - Take back a rejection, wherever it was made (P1)

**Independent Test**: reject in each place, reopen, restore, promote.

- [ ] T004 [US1] Core test of the 4 places and the 3 older forms: listed, refused, restored, promoted; damaged records; second restore; in tests/core_standalone/rejection_sources_check.cpp
- [ ] T005 [US1] Window test: reject a row of the running and the reopened session, restore in Candidate decisions (the row stored during a stopped run: tests/gui/test_mg4103_composer_keeps_each.cpp); a rejection made while the song can't be written is stored by the next save; in tests/gui/test_mg2900_restore_every_rejection.cpp
- [ ] T006 [US1] Write the shared record with the inbox's rejection in the same transaction in src/orchestration/guided_mode.cpp
- [ ] T007 [US1] Store the shared record before the session state for the three ways to reject in src/gui/composer_session.cpp; a record that couldn't be stored is tried again at each save
- [ ] T008 [US1] Read the rejected versions once for a refresh in src/gui/candidate_decisions_panel.cpp

## Phase 4: User Story 2 - The restored proposal is the same proposal (P1)

**Independent Test**: compare six properties, the head, the task and the number of requests.

- [ ] T009 [US2] Core test: notes, content hash, record hash, role, provider and model, the history in order, the head of main, the task's state and transition count, 0 requests, and a kill before and after the restore's write, in tests/core_standalone/rejection_sources_check.cpp

## Phase 5: User Story 3 - The command line follows the newest decision (P2)

**Independent Test**: reject on the command line, restore, list, accept.

- [ ] T010 [US3] Test: reject, restore, listed as staged, accepted; and rejected, restored, rejected again, in tests/gui/test_mg4888_rejected_everywhere.cpp (it runs the command line and the window)
- [ ] T011 [US3] Take the state from the shared reader in src/cli/studio/studio_proposals.cpp and in the accepted record of src/gui/document.cpp

## Phase 6: Polish

- [ ] T012 Update the interface comments and the sentence about rejections in the guide under docs/guides
- [ ] T013 Run the neighbours of quickstart.md and the planted faults, one log each
- [ ] T014 Renew the generated lists as the last commit when the build changes them

## Dependencies

T002 before T003; T003 before T006, T007, T008, T011. T004 and T009 share a file and run in order. T005 is independent of them [other file]. T013 needs a build; T014 is last.

## Parallel example

T006 (core) and T007 (window) touch different files after T003.

## Implementation strategy

The reader first (T002, T003): it already makes every older rejection restorable. Then the writers, then the window.

## Phase 7: Convergence

- [ ] T015 Keep the rejection of an older composer session as the first step of the history after a restore, in src/workspace/storage_budget.cpp per US2/AC2, FR-005 (partial)
- [ ] T016 Refuse the approval of a stored proposal that is rejected, in src/workspace/service.cpp, with cases in tests/core_standalone/rejection_sources_check.cpp and tests/gui/test_mg2900_restore_every_rejection.cpp per FR-011 (missing)
