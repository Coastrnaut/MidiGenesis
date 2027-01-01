# Tasks: Drafts survive when the program stops after a pause

**Input**: Design documents from `specs/4387-mg-4387-drafts-survive-a-stop-after-pause/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/record-of-the-run.md

**Tests**: asked for by the spec (a check on the person's way and a planted fault for each requirement). GUI checks run offscreen and press the real buttons. No provider, no network.

## Phase 1: Setup

- [x] T001 Search `src/` again for calls of `checkpoint(` with no text; a new one since research.md R5 is added there and to the task it belongs to (searched on 2026-12-23 on integ/gate-2: none)
- [x] T002 Register the checks `backlog.mg_4387.*` of the spec's table in the CMake files that hold `backlog.mg4405.*` and the core checks, with label and offscreen environment as their neighbors

## Phase 2: Foundation (blocks all stories)

- [x] T003 Write `ac01_one_step` and `ac01_damaged_text` in a new check file in `tests/core_standalone/`: all rows of `contracts/record-of-the-run.md`, on the store in memory; in `ac01_damaged_text` the damaged record and its bytes are compared byte for byte after Pause, Resume and "Save and close" (FR-004, FR-008)
- [x] T004 `checkpointKeepingDraft` in `include/midigenesis/workspace/service.h` and `src/workspace/service.cpp`: takes over the `draftHash` of the branch's newest record inside the write transaction, without reading the text; `checkpoint` keeps its behaviour; one shared local body (FR-001, FR-003, FR-004, FR-007, FR-008)

## Phase 3: User Story 1 - Pause, and nothing typed is lost (P1)

**Goal**: A pause keeps everything typed.

**Independent test**: `backlog.mg_4387.ac01_pause_then_killed`, `ac01_pause_other_branch_and_back`, `ac01_late_pause`, `ac01_typed_just_before`, `ac01_text_not_stored`, `ac01_nothing_sent`.

- [ ] T005 [US1] Write these six checks first, as new cases of `tests/gui/test_save_and_close_closes.cpp` (same window, same helpers); the text is recorded and the window clean before Pause, except in `ac01_typed_just_before`; see the first two, `ac01_late_pause` and `ac01_typed_just_before` fail on today's code (FR-001, FR-002, FR-005, FR-006, FR-010)
- [x] T006 [US1] Pause in `src/orchestration/pause_resume.cpp:149` uses `checkpointKeepingDraft` (FR-002)
- [x] T007 [US1] `keepDraftsNow` in `src/gui/document.h` and `src/gui/document.cpp`; the function that `pause()` and `saveAndClose()` call first in `src/gui/session_controls_bar.h` and `src/gui/session_controls_bar.cpp`, with the sentence of the contract; set in `src/gui/studio_shell.cpp` at the run controls (FR-005, FR-006)

## Phase 4: User Story 2 - "Save and close" keeps it in every order (P1)

**Goal**: The button does what it says.

**Independent test**: `backlog.mg_4387.ac02_paused_then_save_close`, `ac03_normal_close`.

- [x] T008 [US2] Write both checks in the file of T005; the first with Pause, a new version, "Save and close" and Cancel at the closing question (FR-002, FR-003, FR-009)
- [x] T009 [US2] `saveAndClose` in `src/orchestration/session_controls.cpp:277-306` uses `checkpointKeepingDraft`; its own reading of the newest record and the comparison of versions go away; `tests/core_standalone/session_controls_check.cpp` passes unchanged (FR-002, FR-003, FR-009)

## Phase 5: User Story 3 - An AI session doesn't hide typed text (P2)

**Goal**: The same on the draft branch.

**Independent test**: `backlog.mg_4387.ac01_autonomous_result`.

- [x] T010 [US3] Write the check in the file of T003: text on both branches, one stored result by each of the two ways, each branch has its own text (FR-002, FR-007)
- [x] T011 [P] [US3] `src/orchestration/autonomy/autonomous_mode.cpp:263` and `src/orchestration/autonomy/autonomy_loop.cpp:729` use `checkpointKeepingDraft` (FR-002)

## Phase 5b: Resume, and the reader (added 2026-12-25)

**Goal**: The record of Resume keeps the text, too, and an empty newest record hides nothing.

**Independent test**: `backlog.mg_4387.ac01_resume`, `ac04_empty_newest`, `ac01_damaged_text`.

- [ ] T017 [US1] Write `ac01_resume` and `ac04_empty_newest` in `tests/core_standalone/mg4387_typed_text_check.cpp`, and in `ac01_damaged_text` the record of Resume, the open and the recovery check; see them fail on the code of main (FR-002, FR-004, FR-008, FR-012)
- [x] T018 [US1] `draftCheckpoints` in `include/midigenesis/workspace/store.h`, `src/workspace/store.cpp` and `src/workspace_qt/sqlite_store.cpp`; `draftCheckpoints` and `draftOf` in `include/midigenesis/workspace/service.h` and `src/workspace/service.cpp`; `checkpointKeepingDraft` takes the newest record that has a text (FR-001, FR-012)
- [x] T019 [US1] `storedDrafts` in `include/midigenesis/workspace/plan_bridge.h` and `src/workspace/plan_bridge.cpp`; `latestDrafts` gives its text; `src/workspace/startup_recovery.cpp` and `src/workspace/branch_switch.cpp` use it; all rows of the second table of `contracts/record-of-the-run.md` (FR-008, FR-012)
- [x] T020 [US1] Resume in `src/orchestration/pause_resume.cpp` uses `checkpointKeepingDraft` instead of reading and writing in two steps (FR-002, FR-004, FR-008)
- [x] T021 [US1] Two expectations change because FR-012 replaces what they said: `tests/core_standalone/checkpoint_residual_check.cpp` ac02 (MG-2454: "a checkpoint without drafts lists nothing") and `tests/core_standalone/workspace_plan_bridge_check.cpp` (MG-326: a text of another kind hides the older one); the stand-in stores in `tests/core_standalone/damage_context_check.cpp` and `tests/core_standalone/workspace_durability_check.cpp` pass the new question on (FR-012)
- [x] T022 [P] [US1] The paragraph on an open after a crash in `docs/architecture/README.md`; amendments in `specs/2454-*/amendments/` and `specs/326-*/amendments/` (FR-012)

## Phase 5c: On the main of 2026-12-31

- [x] T023 [US1] `pauseRun()` and `closeWithRun()` in `src/gui/session_controls_bar.cpp` (MG-4749, new on main) store the typed text after `holdSends()`; first the case `typedDuringARun` in `tests/gui/test_run_controls_stop_sends.cpp` for Pause and "Save and close" (FR-005, FR-006)
- [x] T024 [US1] `draftsToExtend` in `include/midigenesis/workspace/plan_bridge.h` and `src/workspace/plan_bridge.cpp`, used by `saveDraft`, `src/composer/quickstart.cpp` and `src/cli/studio/studio_song.cpp`; `ac01_damaged_text` checks it, and the record and its bytes, byte for byte, by `storedBlobBytesForTest` in `src/workspace/store.cpp` (FR-008)
- [x] T025 [US1] The stand-in readers of `tests/core_standalone/budget_limits_check.cpp` and `tests/core_standalone/pass_through_reader.h` pass the new question on (FR-012)

## Phase 6: Documents and proof

- [x] T012 [P] One sentence at the session controls in `docs/guides/ai-composer.md`, in both places that describe them; check `ac01_page` (FR-011)
- [x] T013 [P] Amendments in `specs/370-mg-370-pause-and-resume/amendments/` and for MG-4405 (in `amendments/` when it is recorded, else by its owner in its data model)
- [ ] T014 Plant each fault of the spec's table once, see exactly its check red, and take it back
- [ ] T015 Targeted run: the line in `quickstart.md`, the checks of the changed test folders, and `agent-ninja-product`, because `tests/` changes (FR-009)
- [ ] T016 `/speckit-converge`; checklists read by an independent reader before the merge

## Dependencies

- T003 and T004 before everything else. T005 before T006 and T007; T008 before T009; T010 before T011.
- T018 completes T004, T019 after T018, T020 after T004, T021 with T019. All of Phase 5b before T014-T016.
- The stories don't need each other after T004; T008 uses the check file of T005.

## Parallel example

After T004: T006/T007 (`pause_resume.cpp`, `src/gui`) beside T010/T011 (`autonomy/`) and T012.

## Implementation strategy

T001-T007 alone close AC-1, and with T008-T009 AC-2 and AC-3. User Story 3 is two lines and one check; it goes along.
