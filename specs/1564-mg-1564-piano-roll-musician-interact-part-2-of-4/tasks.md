# Tasks: MG-1564 Initial-axis drag, keyboard reach in dense chords, open a finding in the roll

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/roll-texts.md](contracts/roll-texts.md), [quickstart.md](quickstart.md)
**State**: spec ahead; every box stays open until built and run in a shared round. Tests first. Planted faults are patch files outside the repository.
**Regex**: `^(backlog\.cap_0197\.ac0[345]_.*|backlog\.cap_0192\.ac03_.*|core\.pianoroll_mg1564)$`

## Phase 1: Setup

- [ ] T001 In tests/pianoroll.cmake (pattern of lines 119-121: `mg_test_program(mg_core_tests ...)`, link mg_core, `mg_apply_flags`) add the Qt-free program pianoroll_mg1564_check (tests/core_standalone/pianoroll_mg1564_check.cpp) with `add_test(NAME core.pianoroll_mg1564 COMMAND mg_core_tests pianoroll_mg1564_check)` and PASS_REGULAR_EXPRESSION "pianoroll_mg1564_check: OK" (as lines 122-123); in tests/qt/CMakeLists.txt beside line 985 (RESOURCE_LOCK qt-offscreen, TIMEOUT 300, the same ENVIRONMENT) register backlog.cap_0197.ac03_drag_keeps_initial_axis `COMMAND mg_studio_tests test_mg1564_axis_drag`, backlog.cap_0197.ac04_keyboard_reaches_dense_notes `COMMAND mg_studio_tests test_mg1564_dense_keyboard`, backlog.cap_0197.ac05_open_finding_in_roll `COMMAND mg_studio_tests test_mg1564_open_finding`

## Phase 2: User Story 2 - Reach every note from the keyboard (P1)

- [ ] T002 [P] [US2] In tests/core_standalone/pianoroll_mg1564_check.cpp: a scene of four bars of five-note chords, one chord locked, the last bar's notes late; walking `stepCursor(Next)` from none visits every note once in (start, pitch, id) order, locked ones included; `stepCursor` with `extend` never adds a locked note to the selection; planted fault "locked-skipped" (patch file: `stepCursor` walks `scopeOrder`) fails the count
- [ ] T003 [P] [US2] Write tests/gui/test_mg1564_dense_keyboard.cpp through the main window's roll: Ctrl+Right to the end visits every note; on a locked stop the status line contains "(locked, read only)", the selection is empty, Delete / Alt+arrows / velocity keys are refused (`pianoroll.empty_selection` or the lock refusals) and the document revision is unchanged after the whole walk
- [ ] T004 [US2] In include/midigenesis/pianoroll/select.h and src/pianoroll/select.cpp add `cursorOrder` (as `scopeOrder` without the `!n.locked` filter of `selectable`, lines 15-17); `stepCursor` uses it; in src/pianoroll/gesture.cpp (420-426) a locked cursor note leaves the selection empty instead of selecting it
- [ ] T005 [US2] In src/gui/pianoroll_raster.cpp show "<note> (locked, read only)" in the status and accessible text when the cursor rests on a locked note; the note menu (`openNoteMenu`), which makes the cursor's note the selection, refuses there with `pianoroll.note_locked`; docs/guides/professional.md (cursor keys) says that locked notes are stops

## Phase 3: User Story 3 - Open a finding in the roll (P1)

- [ ] T006 [P] [US3] Write tests/gui/test_mg1564_open_finding.cpp through the main window: a finding whose first note is on a non-active track in a bar outside the view; Enter on its row: that track is active, the view's time range contains the finding's bar, both notes selected when in scope; second note on a track outside the new scope: only the first selected and the contract status line names the other track; planted fault "open-without-scroll" (patch file) fails the "bar in view" check
- [ ] T007 [US3] In src/gui/pianoroll_raster.cpp `selectFinding` (1822-1857): activate the first note's track through the `switchActiveTrack` path, resolve in the new scope, leave out and name an out-of-scope second note, then scroll to the finding's bar without a zoom change
- [ ] T014 [US3] FR-006: in src/gui/pianoroll_raster.cpp `listVoiceFindings` and in src/gui/roll_resize_bar.cpp the More-menu entry "List voice-leading findings"; tests/gui/test_mg1564_open_finding.cpp opens the list through it and checks the texts for nothing found and for a song that cannot be checked; docs/guides/professional.md names it

## Phase 4: User Story 1 - Drag along one axis (P2)

- [ ] T008 [P] [US1] In tests/core_standalone/pianoroll_mg1564_check.cpp: with `setFirstAxisLock(true)` a move drag of (+40, +5) px then (+40, +60) keeps every pitch (axis time fixed at 6 px); a drag first (+1, +8) keeps every start; with the lock off the second path changes pitch (today); planted fault "axis-from-whole-path" (patch file: the axis is picked again on every move) changes pitch on the (+40, +60) path
- [ ] T009 [P] [US1] Write tests/gui/test_mg1564_axis_drag.cpp through the main window's roll: turn on "Keep the first drag direction" from the More menu, drag three selected notes 40 px right then down: pitches unchanged after release, one Move edit; option off: pitch changes
- [ ] T010 [US1] In include/midigenesis/pianoroll/gesture.h and src/pianoroll/gesture.cpp (230-246) add `setFirstAxisLock(bool)` and the fixed axis set at 6 px of travel (ties: time), ignoring `constrain_` for moves while on; resizes unchanged
- [ ] T011 [US1] In src/gui/roll_resize_bar.cpp add the checkable More-menu option "Keep the first drag direction" (off at each start), set by `setKeepDragDirection` in src/gui/pianoroll_raster.cpp; name it in docs/guides/professional.md

## Phase 5: Polish

- [ ] T012 After the shared build: run the regex and tests/core_standalone/pianoroll_selection_check.cpp, pianoroll_tools_check.cpp and the MG-1565 findings tests; apply each planted-fault patch once and see its test fail; cite backlog.cap_0192.ac03 for AC-1/AC-2
- [ ] T013 Converge: table of FR-001..FR-006, SC-001, SC-002 and AC-1..AC-6 to code line and assertion, by hand

## Dependencies

T001 first. US2 (T002-T005), US3 (T006-T007, T014) and US1 (T008-T011) touch shared files (gesture.cpp, pianoroll_raster.cpp) but different functions; run them in this order in one branch, or split US1 into its own id as the spec proposes. Tests before code in each story. T012-T013 last.
