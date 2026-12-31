# Tasks: An approved change is never shown as waiting after a stop

**Input**: Design documents from `/specs/2901-mg-2901-additions-mg-561-pcps/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/decided-drafts.md

**Tests**: required by the acceptance; each has a planted fault as a patch outside the repository. A task is ticked only from a build or test log.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4; every named test Passed there. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1 (kept as reads-g34d-block1.md, sha256 e95547ca30), read at cd0451833d. "Core" is core.decided_drafts no. 5778, "window" is test_mg2901_approval_known_after_stop no. 1914. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32: core, window; g34d) Register `core.decided_drafts` (tests/core_standalone/decided_drafts_check.cpp) in tests/candidate_decisions.cmake and the window test's libraries in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 (gate 32: core; g34d) Read the taken drafts (approval with a named draft, promotion, limited promotion, chosen parts) and the approvals that name none, in include/midigenesis/workspace/decided_drafts.h and src/workspace/decided_drafts.cpp
- [x] T003 (gate 32: core; g34d) Core test of the reader: each kind, an ordinary merge that doesn't count, an unreadable event list that gives an error, in tests/core_standalone/decided_drafts_check.cpp

## Phase 3: User Story 1 - The composer session knows what is in the song (P1)

**Independent Test**: approve, stop after each write, reopen, compare the song with the row.

- [x] T004 (gate 32: core; g34d) [US1] Correct a session record by the table of data-model.md ("The first fact that holds decides, in this order") in src/workspace/decided_drafts.cpp
- [x] T005 (gate 32: core; g34d) [US1] Core test: applied, withdrawn, unchanged, another branch, a later edit and an undo, in tests/core_standalone/decided_drafts_check.cpp
- [x] T006 (gate 32: window; g34d) [US1] Use the correction when a saved session is opened, and say when it couldn't be worked out, in src/gui/composer_session.cpp
- [x] T007 (gate 32: window; g34d) [US1] Window test for a running, a reopened and a stored-during-run row: stop before the version, stop between the two writes, no stop; approve and reject refused with no version and no record added; 0 requests; in tests/gui/test_mg2901_approval_known_after_stop.cpp

## Phase 4: User Story 2 - The proposal list knows it too (P2)

**Independent Test**: accept on the command line and in the window, stop before the accepted record, list.

- [x] T008 (gate 32: window; g34d) [US2] Take "accepted" and the version from the reader in src/cli/studio/studio_proposals.cpp
- [x] T009 (gate 32: window; g34d) [US2] Test: a stopped acceptance on the command line, a stopped whole promotion and a stopped limited promotion in the window; listed as accepted, accept and reject refused; in tests/gui/test_mg2901_approval_known_after_stop.cpp

## Phase 5: User Story 3 - What can't be known is said (P3)

**Independent Test**: an approval that names no draft, reopened with waiting proposals.

- [x] T010 (gate 32: window; g34d) [US3] Show "It isn't known whether this change is in the song." for an unknown row in src/gui/composer_session.cpp
- [x] T011 (gate 32: window; g34d) [US3] Test: the sentence, no Approve and no Reject, in tests/gui/test_mg2901_approval_known_after_stop.cpp

## Phase 6: Polish

- [ ] T012 Run the neighbours of quickstart.md and the planted faults, one log each
- [x] T013 (gate 32: governance.interface_index no. 877, governance.test_audit_selftest no. 3589, governance.test_audit_planted no. 3590; g34d) Renew the generated lists as the last commit when the build changes them

## Dependencies

T002 before T004, T006 and T008. T003 and T005 share a file; T007, T009 and T011 share a file. T012 needs a build; T013 is last.

## Parallel example

T006 (window) and T008 (command line) touch different files after T004.

## Implementation strategy

The reader and the composer session first (US1), then the command line, then the unknown state.
