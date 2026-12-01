# Tasks: MG-520 Piano key audition

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/key-audition-api.md, quickstart.md
**Tests**: required (test-first; red-phase log in `.autonomy/evidence/MG-520/`).

## Phase 1: Setup

- [X] T001 Extend the informs lists of S300 (QWidget events) and S151 (MIDI 1.0 summary) with MG-520 in docs/research/sources.json and source-register.md; write docs/round3/research/mg-520-piano-key-audition.md

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/gui/test_key_audition.cpp (studio, RUN_SERIAL in tests/CMakeLists.txt) covering US1-US4
- [X] T003 [P] Add `lockedProgramRefused` to tests/unit/test_edit.cpp (`edit.locked`)
- [X] T004 Record the red-phase build in .autonomy/evidence/MG-520/red-phase-build.log

## Phase 3: User Story 1 - hear a pitch (P1)

- [X] T005 [US1] Implement `KeyAuditioner` (press/release, "at most kMaxHoldSeconds = 4.0", owner instrument_preview with label "key audition") in src/gui/key_audition.{h,cpp}
- [X] T006 [US1] Implement `PianoKeyboardWidget` (row and viewport mappings, mouse press/glide/release) in src/gui/key_audition.{h,cpp}; add `PianoRollWidget::topPitch()` in src/gui/editors.h
- [X] T007 [US1] MainWindow: keyboard strip beside the roll, active track from the roll, backend from the instrument preview; accessors (src/gui/mainwindow.{h,cpp})

## Phase 4: User Story 2 - no stuck notes (P1)

- [X] T008 [US2] Stop paths: focus out, hide, Escape, application deactivation, preemption, destruction; test each leaves the transport not playing and the next read silent; a press outside 0..127 is ignored (analysis C1) (tests/gui/test_key_audition.cpp)

## Phase 5: User Story 3 - keyboard and assistive access (P2)

- [X] T009 [US3] Up/Down focus, Space/Enter press and release, auto-repeat ignored, accessible name/description; the strip accepts ShortcutOverride for Space, Enter, Escape, Up and Down while focused so the global Play shortcut does not fire (analysis I1); test in tests/gui/test_key_audition.cpp that Space auditions and the song is not toggled

## Phase 6: User Story 4 - locked program box (P2)

- [X] T010 [US4] `edit::setTrackProgram` refuses locked tracks (src/generators/edit.cpp); TrackPanel program box disabled on locked tracks and refreshed on refusal (src/gui/editors.cpp); studio test: locked program unchanged, no undo step; unlocked change is one undo step

## Phase 7: Polish

- [X] T011 Capability map row for `pianoKeyboard`, regenerate the UX inventory (docs/round3/ux)
- [X] T012 Release build -j 16; targeted ctest (key_audition, test_edit, studio, transport, instrument, ux) and the full Release suite; core-only build and ctest; logs and README in .autonomy/evidence/MG-520/

**Optional real validation (owner)**: listen to key auditions with a real audio device.

## Phase 8: Convergence

- [X] T013 Document the keyboard strip auto-hide (parent area below 160 px keeps the roll its room) and the focus-region rename to `pianoRollArea` (keyboard.md, test_focus_traversal) in docs/round3/research/mg-520-piano-key-audition.md and .autonomy/evidence/MG-520/README.md per plan: MainWindow strip (unrequested)
