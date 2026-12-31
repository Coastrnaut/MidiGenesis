# Tasks: An approval names only the draft that belongs to it

**Input**: Design documents from `specs/4319-mg-4319-approval-names-only-its-own-draft/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/edited.md

**Tests**: asked for by the spec (SC-005)

## Phase 1: Setup

- [x] T001 (`closeout/boxes-gate12.md` at 6ce317f03b; tests/qt/CMakeLists.txt:1074-1081, built and run in gate 11, MG-1807 run 20261228T052659Z) Link Qt6::Sql to test_mg4147_approval_draft and register the new slots in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4147.ac01 green in gate 11, MG-1807 run 20261228T052659Z) The rule `sameChange` (role and summary; a record without a role passes) in src/gui/composer_session.cpp (FR-001)

## Phase 3: User Story 1 - A new answer never counts as saved because of an older draft (P1)

**Goal**: an answer without its own draft counts as not saved until it is stored.

**Independent Test**: `backlog.mg_4147.ac01`, slot resumedAnswerNotStored

- [x] T003 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4147.ac01 green in gate 11, MG-1807 run 20261228T052659Z) [US1] Test resumedAnswerNotStored (stored later; stored later when the song has moved on) with a song that refuses the session's drafts, in tests/gui/test_mg4147_approval_draft.cpp (SC-001, SC-002)
- [x] T004 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4147.ac01 green in gate 11, MG-1807 run 20261228T052659Z) [US1] `persist` looks at every waiting change, drops a draft that doesn't stand for it, and stores the new one on the run's version, in src/gui/composer_session.cpp (FR-002, FR-003, FR-004)
- [x] T005 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4147.ac01 green in gate 11, MG-1807 run 20261228T052659Z) [US1] `keepAnswerNow` drops the older entry before it stores the new draft, in src/gui/composer_session.cpp (FR-002)
- [x] T006 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: composer_session.cpp:94, 1559, 2145-2168, 2359; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 1925, 2358-2360, 5709 Passed) The draft stored after a run keeps id, role, summary, status and the limit mark, in src/gui/composer_session.cpp (FR-006)

## Phase 4: User Story 2 - The record of an approval names the right draft or none (P2)

**Goal**: a version names the draft of the approved change, or none.

**Independent Test**: `backlog.mg_4147.ac01`, slots approvalStoresItsDraftFirst and resumedAnswerNotStored (approved before it could be stored)

- [x] T007 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4147.ac01 green in gate 11, MG-1807 run 20261228T052659Z) [US2] Test approvalStoresItsDraftFirst and the third row of resumedAnswerNotStored in tests/gui/test_mg4147_approval_draft.cpp (SC-003)
- [x] T008 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4147.ac01 green in gate 11, MG-1807 run 20261228T052659Z) [US2] `approveRow` asks for the change's own draft, saves the session once when there is none, and names none when there still is none, in src/gui/composer_session.cpp (FR-005)

## Phase 5: User Story 3 - "Edited" speaks of the music (P3)

**Goal**: a lock is no edit.

**Independent Test**: the core check of the revision metadata, and `backlog.mg_4147.ac02`

- [x] T009 (`closeout/boxes-gate12.md` at 6ce317f03b; core.workspace_revision_metadata_standalone green in gate 11, MG-1807 run 20261228T052659Z) [P] [US3] Test the same music with a lock in tests/core_standalone/workspace_revision_metadata_check.cpp (SC-004)
- [x] T010 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4147.ac01 and ac02 green in gate 11, MG-1807 run 20261228T052659Z) [US3] Tests: the lock cases of MG-4147 expect `edited` no, and unreadableDraftLeavesEditedOut, in tests/gui/test_mg4147_approval_draft.cpp (SC-004, FR-007)
- [x] T011 (`closeout/boxes-gate12.md` at 6ce317f03b; core.workspace_revision_metadata_standalone green in gate 11, MG-1807 run 20261228T052659Z) [US3] `revisionMetadata` compares the music and sets `editedKnown` in src/workspace/service.cpp and include/midigenesis/workspace/service.h (FR-007)
- [x] T012 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4147.ac02 green in gate 11, MG-1807 run 20261228T052659Z) [US3] `edited` is left out when it isn't known, in src/cli/studio/studio_branch.cpp; the same in docs/cli/README.md (FR-007)

## Phase 6: Polish

- [x] T013 (`closeout/boxes-gate12.md` at 6ce317f03b: the text reached the lead and the owner, entry B28 of the approved list) Give the text for the release notes (spec.md, Assumptions) to the lead with the report (FR-008)
- [ ] T014 Plants, one at a time, each red and then restored: an id that has a draft is enough and the draft named by its id alone (resumedAnswerNotStored), the stored contents decide about `edited` (core check, lock cases), not stored first (approvalStoresItsDraftFirst), a record without a role counts as another role (composerApproveNamesDraft), in tests/gui/test_mg4147_approval_draft.cpp and tests/core_standalone/workspace_revision_metadata_check.cpp (SC-005)

## Dependencies

T001 and T002 first. The stories are independent after that; T007's third row needs T004 and T005. T014 last.

**Parallel**: T009 beside the window's tests.

## Implementation Strategy

User Story 1 alone already ends the loss of a paid answer. Stories 2 and 3 repair the record.
