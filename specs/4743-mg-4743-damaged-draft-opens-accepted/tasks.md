# Tasks: A song with a damaged newest draft still opens at its accepted version

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/unreadable-drafts.md

**Tests**: asked for; each story's test comes before its code. A box is ticked by an independent reader from a named build or test log.

## Phase 1: Setup

- [ ] T001 Register `backlog.mg_4743.*` in tests/qt/CMakeLists.txt and link tests/gui/test_damaged_draft_opens.cpp with the song file's library

## Phase 2: Foundational

- [ ] T002 tests/core_standalone/mg5220_stage_drafts_check.cpp, mode `start_mark`: a damaged draft under a start mark without an older text stays in the answer, and `draftsToExtend` refuses
- [ ] T003 src/workspace/plan_bridge.cpp: `storedDrafts` keeps the unreadable drafts under a start mark; `RestoredTexts::unreadable` and `older`
- [ ] T004 include/midigenesis/workspace/unreadable_drafts.h and src/workspace/unreadable_drafts.cpp: `unreadableDrafts`, `damagedDrafts`, `unreadableDraftsText`, `unreadableDraftsStatus`; no reader is held during a call

## Phase 3: User Story 1 - The song opens (P1)

**Goal**: opening and switching show the accepted version, and the person is told.
**Independent test**: `backlog.mg_4743.ac01_damaged_draft_opens`, `backlog.mg_4743.ac02_other_branch`

- [ ] T005 [US1] tests/gui/test_damaged_draft_opens.cpp: `damagedNewestDraftOpens`, `damagedDraftOnAnotherBranch`, on a real song file
- [ ] T006 [US1] src/gui/document.h and src/gui/document.cpp: `SongDamage::drafts` from the check's thread; the list of the open song, renewed at a switch
- [ ] T007 [US1] src/gui/mainwindow.h and src/gui/mainwindow.cpp: `showUnreadableDrafts`, one warning per draft and opening, a few words in the status line

## Phase 4: User Story 2 - The older draft is offered (P1)

**Goal**: the older text is in the editor and is called older.
**Independent test**: the same cases, and `backlog.mg_4743.no_draft_opens_writable`

- [ ] T008 [US2] tests/gui/test_damaged_draft_opens.cpp: the editor's text and the sentence with branch and time, on the branch in front and on another; `noDraftAtAllOpensWritable`
- [ ] T009 [US2] src/workspace/unreadable_drafts.cpp: the words for the older draft in the three cases of the contract

## Phase 5: User Story 3 - The damaged bytes are kept (P1)

**Goal**: nothing changes the song file.
**Independent test**: `backlog.mg_4743.ac01_damaged_draft_opens`, `backlog.mg_4743.many_under_newer_records`

- [ ] T010 [US3] tests/gui/test_damaged_draft_opens.cpp: the file's bytes before the opening and after the closing, a refused edit, a second opening; `manyUnderNewerRecords`: records of a pause on top, five damaged drafts, the first record is told
- [ ] T011 [US3] tests/gui/test_damaged_draft_opens.cpp: `songWithoutDamageSaysNothing`

## Phase 6: User Story 4 - The damage report says that it is a draft (P2)

**Goal**: a draft is called a draft.
**Independent test**: `core.damage_context`

- [ ] T012 [US4] tests/core_standalone/damage_context_check.cpp: a draft's words, and those of a part that is neither
- [ ] T013 [US4] include/midigenesis/workspace/damage_context.h and src/workspace/damage_context.cpp: the drafts in the index and their words

## Phase 6b: The text can't be checked, and records over a damaged text (FR-010, FR-011)

**Goal**: the music never waits for the text, and nothing older passes for the newest in a later record.
**Independent test**: `backlog.mg_4743.text_not_checked`, `text_not_checked_at_switch`, `nothing_on_an_older_text`, `core.workspace_checkpoint_standalone`

- [ ] T017 tests/core_standalone/workspace_checkpoint_check.cpp: `checkDamagedText` (damaged, couldn't be checked, no draft at all)
- [ ] T018 tests/gui/test_damaged_draft_opens.cpp: `opensWhenTextCannotBeChecked`, `switchesWhenTextCannotBeChecked`, `nothingBuiltOnAnOlderText`, on a real song file
- [ ] T019 include/midigenesis/workspace/checkpoint_scheduler.h and src/workspace/checkpoint_scheduler.cpp: the table of the contract
- [ ] T020 src/gui/document.cpp and src/gui/mainwindow.cpp: `lookAtTypedText` at the opening and the switch; the warning; `saveDraftOn` refuses
- [ ] T021 src/workspace/startup_recovery.cpp: a text that can't be read doesn't stop the recovery check, and a look that fails is among its reasons (`backlog.mg_4743.text_not_checked_recovery`)
- [ ] T022 src/workspace/storage_budget.cpp, with tests/core_standalone/rejection_sources_check.cpp: rejections come from the newest typed text (MG-4387 FR-012), and the clean-up keeps a branch with a typed text

## Phase 7: Polish

- [ ] T014 Build `mg_core_tests` and `mg_studio_tests` and run the five lines of quickstart.md
- [ ] T015 Planted faults, each red and taken back: the opening refuses; the switch refuses; the draft isn't named; the older draft without a word; the time of a later record; other branches left out; the song opens for writing; the report's old words; a failed look at the text stops the opening; the start record holds the older text
- [ ] T016 The new words with their places for the owner's list

## Dependencies

T001 first. T002 before T003 before T004. T005 before T006 before T007. T008 before T009. T010 and T011 after T007. T012 before T013; both are independent of T005..T011. T017 and T018 before T019 to T021. T014 after all code; T015 after T014.

## Parallel example

T012 and T013 touch other files than T005..T011 and can go beside them after T003.

## Implementation strategy

Stories 1 to 3 together are the smallest useful step: the song opens, nothing older passes for the newest, and nothing is lost. Story 4 follows.
