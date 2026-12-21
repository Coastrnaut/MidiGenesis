# Tasks: Compare and accept with the keyboard alone

**Input**: design documents in `specs/1382-mg-1382-a-b-player-musician-interact/`
**Tests**: requested (constitution V), written with the code; their run is deferred to the final test run.

## Phase 1: Setup

- [x] T001 Search `docs/lab/engineering/rounds/round3/ux/keyboard.md` and `src/gui` for uses of Ctrl+P, Ctrl+. and Ctrl+Shift+A and record the result in `research.md` (FR-008)

## Phase 2: Foundational

- [x] T002 Give each shortcut of `src/gui/ab_audition_panel.cpp` its own id and list name as in `contracts/keyboard-accept.md`, and keep the panel scope set in `src/gui/compare_dock.cpp` (FR-002)

## Phase 3: User Story 1 - Listen and switch (P1)

**Goal**: play, pause, stop and switch by key. **Independent test**: each key once in `keyboardAccept`.

- [x] T003 [US1] Add the play and stop shortcuts beside the switch shortcut in `src/gui/ab_audition_panel.cpp` (FR-001, FR-003)

## Phase 4: User Story 2 - Accept (P1)

**Goal**: one question, then exactly one new version. **Independent test**: No, then Yes, with the versions counted.

- [x] T004 [US2] Write the tests in `tests/gui/test_ab_audition.cpp`: No leaves the history unchanged, Yes adds one version, refusals for nothing open, no writable branch and no change
- [x] T005 [US2] Add the accept button, its state with a reason and the outcome line to `src/gui/ab_audition_panel.cpp` (FR-003, FR-006)
- [x] T006 [US2] Preview, question and acceptance in `src/gui/compare_dock.cpp`, with "No" chosen at first and the focus returned (FR-004, FR-005, FR-006)
- [x] T007 [US2] Supply the person's branch and show the new version in `src/gui/studio_shell.cpp` (FR-007)

## Phase 5: User Story 3 - Find the shortcuts (P2)

**Goal**: list and panel name the keys. **Independent test**: the list test against `keyboard.md`.

- [x] T008 [US3] Show the current keys in one line of `src/gui/ab_audition_panel.cpp`, also after a key was changed (FR-002)
- [x] T009 [P] [US3] Add the three new rows to `docs/lab/engineering/rounds/round3/ux/keyboard.md`

## Phase 6: Checks

- [x] T010 Register `gui.ab_audition.keyboard_accept` in `tests/qt/CMakeLists.txt` and add its row to `tests/test-audit.tsv`
- [x] T011 Compile the touched targets in Release without a warning
- [x] T012 Run the new test, the A/B tests and the shortcut list test (SC-001..SC-004); run deferred to the final test run (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T001, T002, T003, then T004..T007 in order, then T008; T009 at any time; T010..T012 last.

## Implementation strategy

T001..T003 give listening by key (first usable result); T004..T007 add the acceptance; T008 and T009 make the keys findable.

## Phase 7: Review corrections

- [x] T013 Stop without touching anything when the dock or the panel is gone after the question (`src/gui/compare_dock.cpp`, `src/gui/ab_audition_panel.cpp`)
- [x] T014 Make "No" the default and the Escape answer of the question, and test both (FR-004)
- [x] T015 Test the closed dock and the changed branch in `keyboardAccept` of `tests/gui/test_ab_audition.cpp`
- [x] T016 Compile the touched targets in Release without a warning

## Phase 8: Convergence (a test for each half)

- [x] T017 Test slot panelKeysAndTheirNames: the same key pauses, stop goes back to the start bar, the keys do nothing outside the panel, every button names its key, and a changed key is the one named, per FR-001, FR-002, FR-003 and Edge Cases (partial) (written, not run)
- [x] T018 Test slot acceptKeepsLocksAndNewerEdits: a locked note, a newer edit of the same note and a version made while the question is open each refuse the candidate and leave song, candidate and pair; the question counts the changes, per FR-004, FR-005 and FR-006 (partial) (written, not run)
- [x] T019 Test slot abPanelKeysAreFree in tests/gui/test_keyboard_action_map.cpp: no conflict of the four keys in the Studio 2.0 window, per FR-008 (partial) (written, not run)
- [x] T020 Test slot acceptedCandidateIsShown in tests/gui/test_review_hub.cpp: the studio window shows the version after Yes, per FR-007 (missing) (written, not run)

Review of T018 (2026-12-13): the planted pitch was the one the note had, and a lock on the note itself is also a newer edit. Now the candidate sets pitch 47, the track is locked, and each refusal is checked for its own reason.
