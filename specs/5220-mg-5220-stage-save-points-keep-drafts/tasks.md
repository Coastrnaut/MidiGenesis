# Tasks: Save points by stage keep the drafts

**Input**: Design documents from `specs/5220-mg-5220-stage-save-points-keep-drafts/`

**Prerequisites**: MG-4387 on the same branch (`specs/4387-mg-4387-drafts-survive-a-stop-after-pause/tasks.md`); plan.md, spec.md, research.md, data-model.md, contracts/restored-texts.md

**Tests**: asked for by the spec, written before the code. No provider, no network. "Stopped" means: the window goes away without its close, and the song file is opened again.

## Phase 1: Setup

- [ ] T001 Register the checks `backlog.mg_5220.*` of the spec's table: the core ones in `tests/composer_controls.cmake`, the window ones in `tests/qt/CMakeLists.txt`

## Phase 2: Foundation

- [ ] T002 `firstRecords` and `kTextRowLimit` in `include/midigenesis/workspace/plan_bridge.h` and `src/workspace/plan_bridge.cpp`, from the MG-2454 line, with the rule that a record without typed text doesn't break a row (FR-006, FR-009, FR-011)

## Phase 3: User Story 1 - An AI session saves a stage, and nothing typed is lost (P1)

**Goal**: Plan and resume record are there on their own branch after a stop.

**Independent test**: `backlog.mg_5220.ac01_stage_keeps_resume_record`, `ac04_other_branch_in_front`.

- [ ] T003 [US1] Write mode `stage_resume_record` in `tests/core_standalone/mg5220_stage_drafts_check.cpp`: a set with plan and resume record on the session's branch; ten steps of the album loop and one staged result; the set is the same byte for byte (FR-001, FR-002)
- [ ] T004 [US1] Write `stageWithAnotherBranchInFront` in `tests/gui/test_branch_switch_song_text.cpp`: the song file, main in front, a step of the album loop and a staged result on the session's branch, stopped, opened, changed to that branch; its plan is in the editor, main shows its own, the resume record is stored (FR-001, FR-002, FR-004)

## Phase 4: User Story 2 - "Save and close" on a song that went on (P1)

**Goal**: The button keeps the text on a newer version, also without a pause before.

**Independent test**: `backlog.mg_5220.ac03_newer_version`, `ac05_damaged_text`.

- [ ] T005 [US2] Write modes `newer_version` and `damaged_text` in `tests/core_standalone/mg5220_stage_drafts_check.cpp`: "Save and close" of a running run on a newer version; then all three writers over a damaged text, the text named again and its bytes unchanged (FR-003, FR-005)

## Phase 5: User Story 3 - What was applied isn't called a draft (P2)

**Goal**: The line under the editor tells the truth.

**Independent test**: `backlog.mg_5220.ac05_applied`, `ac05_applied_window`.

- [ ] T006 [US3] Write mode `applied` in `tests/core_standalone/mg5220_stage_drafts_check.cpp`: every row of `restoredTexts` in `contracts/restored-texts.md` that names the plan (FR-006, FR-007)
- [ ] T007 [US3] Write `appliedPlanIsNoDraft` in `tests/gui/test_branch_switch_song_text.cpp`: the words after an opening and after a change of the branch; one letter typed makes it a draft (FR-006)
- [ ] T008 [US3] `RestoredTexts` and `restoredTexts` with `planApplied` in `include/midigenesis/workspace/plan_bridge.h` and `src/workspace/plan_bridge.cpp`; asked in `src/gui/document.cpp` at the attach and at a change of the branch, before the start mark; `setAppliedText` in `src/gui/mgl_editor.h` and `src/gui/mgl_editor.cpp`, set in `src/gui/mainwindow.cpp` (FR-006, FR-007, FR-011)

## Phase 6: User Story 4 - A song that lost sight of its text gets it back (P2)

**Goal**: The text is there and named with its time.

**Independent test**: `backlog.mg_5220.start_mark_hides_nothing`, `older_text_named`.

- [ ] T009 [US4] Write mode `start_mark` in `tests/core_standalone/mg5220_stage_drafts_check.cpp`: every row of `storedDrafts` in `contracts/restored-texts.md`, the names and the time (FR-008, FR-009, FR-011)
- [ ] T010 [US4] Write `olderTextIsNamed` in `tests/gui/test_branch_switch_song_text.cpp`: at an opening and at a change of the branch the text is in the editor and the words name branch, time and texts; the next opening says nothing; an emptied text stays empty (FR-008, FR-009)
- [ ] T011 [US4] `typedText`, `underStartMark` and the longer search in `storedDrafts`, and `broughtBack` and `savedAt` in `restoredTexts`, in `include/midigenesis/workspace/plan_bridge.h` and `src/workspace/plan_bridge.cpp` (FR-008, FR-009, FR-011)
- [ ] T012 [US4] `showRestoredTexts` in `src/gui/mainwindow.h` and `src/gui/mainwindow.cpp`: status line and notice, after the other opening messages (FR-009)
- [ ] T013 [US4] Two expectations change, because a set without any key no longer counts as an emptied text: `emptyNewest` in `tests/core_standalone/mg4387_typed_text_check.cpp` and ac02 in `tests/core_standalone/checkpoint_residual_check.cpp` (MG-2454). A text that is emptied under its key stays empty in both (FR-008)

## Phase 7: Proof

- [ ] T014 [P] Put the new words on the lead's list of new texts for the owner
- [ ] T015 Plant each fault of the spec's table once, see its check red, and take it back
- [ ] T016 Targeted run of `quickstart.md`, the MG-4387 checks and the checks of the changed test folders (SC-001 to SC-004)
- [ ] T017 `/speckit-converge`; the boxes are read by an independent reader

## At the join with other lines (not part of this feature)

- MG-1638, `src/workspace/draft_reopen.cpp`: read `storedDrafts` instead of the newest record, and ask `restoredTexts().planApplied` instead of comparing with the shown version only.
- MG-4743, the same file: let go of the reader before the drafts are read.

## Dependencies

- T002 before T008 and T011. T003 to T007, T009 and T010 before the code of their story. T011 before T012 and T013.
- User Stories 1 and 2 need no code here: MG-4387 has it. Their checks are red on main.

## Parallel example

T004, T007 and T010 (one window test file) beside T003, T005, T006 and T009 (one core test file).

## Implementation strategy

User Stories 1 and 2 close AC-1 to AC-4 and the first half of AC-5. User Story 3 closes the second half. User Story 4 is for songs that already lost sight of their text.
