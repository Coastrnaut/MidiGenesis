# Tasks: Restore works for every rejection

**Input**: Design documents from `/specs/2900-mg-2900-additions-mg-509-pcps/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/rejection-records.md

**Tests**: required by the acceptance; each has a planted fault as a patch outside the repository. A task is ticked only from a build or test log.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4; every named test Passed there. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1 (kept as reads-g34d-block1.md, sha256 e95547ca30), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32: core.rejection_sources no. 5777; g34d) Register `core.rejection_sources` (tests/core_standalone/rejection_sources_check.cpp) in tests/candidate_decisions.cmake; the window test is found by its name in tests/gui

## Phase 2: Foundational

- [x] T002 (gate 32: core.rejection_sources no. 5777; g34d) Add the reader of all five forms, with the order rules of data-model.md, in include/midigenesis/workspace/storage_budget.h and src/workspace/storage_budget.cpp; the promotion check, the list of rejected versions and the clean-up's mark use it
- [x] T003 (gate 32: core.rejection_sources no. 5777; g34d) Make the dispositions from the reader in src/orchestration/candidates/candidate_rejection.cpp, and offer the shared record for an open transaction (include/midigenesis/orchestration/candidate_rejection.h)

## Phase 3: User Story 1 - Take back a rejection, wherever it was made (P1)

**Independent Test**: reject in each place, reopen, restore, promote.

- [x] T004 (gate 32: core.rejection_sources no. 5777; g34d) [US1] Core test of the 4 places and the 3 older forms: listed, refused, restored, promoted; damaged records; second restore; in tests/core_standalone/rejection_sources_check.cpp
- [x] T005 (gate 32: test_mg2900_restore_every_rejection no. 1913, test_mg4103_composer_keeps_each no. 1920; g34d) [US1] Window test: reject a row of the running and the reopened session, restore in Candidate decisions (the row stored during a stopped run: tests/gui/test_mg4103_composer_keeps_each.cpp); a rejection made while the song can't be written is stored by the next save; in tests/gui/test_mg2900_restore_every_rejection.cpp
- [x] T006 (gate 32: core.rejection_sources no. 5777; g34d) [US1] Write the shared record with the inbox's rejection in the same transaction in src/orchestration/guided_mode.cpp
- [x] T007 (gate 32: test_mg2900_restore_every_rejection no. 1913; g34d) [US1] Store the shared record before the session state for the three ways to reject in src/gui/composer_session.cpp; a record that couldn't be stored is tried again at each save
- [x] T008 (gate 32: test_candidate_decisions_panel no. 1787; g34d) [US1] Read the rejected versions once for a refresh in src/gui/candidate_decisions_panel.cpp

## Phase 4: User Story 2 - The restored proposal is the same proposal (P1)

**Independent Test**: compare six properties, the head, the task and the number of requests.

- [x] T009 (gate 32: core.rejection_sources no. 5777; g34d) [US2] Core test: notes, content hash, record hash, role, provider and model, the history in order, the head of main, the task's state and transition count, 0 requests, and a kill before and after the restore's write, in tests/core_standalone/rejection_sources_check.cpp

## Phase 5: User Story 3 - The command line follows the newest decision (P2)

**Independent Test**: reject on the command line, restore, list, accept.

- [x] T010 (gate 32: test_mg4888_rejected_everywhere no. 1977; g34d) [US3] Test: reject, restore, listed as staged, accepted; and rejected, restored, rejected again, in tests/gui/test_mg4888_rejected_everywhere.cpp (it runs the command line and the window)
- [x] T011 (gate 32: test_mg4888_rejected_everywhere no. 1977; g34d) [US3] Take the state from the shared reader in src/cli/studio/studio_proposals.cpp and in the accepted record of src/gui/document.cpp

## Phase 6: Polish

- [x] T012 (text: docs/guides/ai-composer.md:218-219; g34d; the owner's answer of 12-30 21:08 on text-only boxes, closeout/owner-answers-gate-17.txt) Update the interface comments and the sentence about rejections in the guide under docs/guides
- [ ] T013 Run the neighbours of quickstart.md and the planted faults, one log each
- [x] T014 (gate 32: governance.interface_index no. 877, governance.test_audit_selftest no. 3589, governance.test_audit_planted no. 3590; g34d) Renew the generated lists as the last commit when the build changes them

## Dependencies

T002 before T003; T003 before T006, T007, T008, T011. T004 and T009 share a file and run in order. T005 is independent of them [other file]. T013 needs a build; T014 is last.

## Parallel example

T006 (core) and T007 (window) touch different files after T003.

## Implementation strategy

The reader first (T002, T003): it already makes every older rejection restorable. Then the writers, then the window.

## Phase 7: Convergence

- [x] T015 (gate 32: core.rejection_sources no. 5777; g34d) Keep the rejection of an older composer session as the first step of the history after a restore, in src/workspace/storage_budget.cpp per US2/AC2, FR-005 (partial)
- [x] T016 (gate 32: core.rejection_sources no. 5777, test_mg2900_restore_every_rejection no. 1913; g34d) Refuse the approval of a stored proposal that is rejected, in src/workspace/service.cpp, with cases in tests/core_standalone/rejection_sources_check.cpp and tests/gui/test_mg2900_restore_every_rejection.cpp per FR-011 (missing)
