# Tasks: Keyboard journeys, focus, small window and large font (MG-1076)

**Input**: `specs/1076-mg-1076-keyboard-journeys-focus-small-window/` (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)

**Tests**: requested (Constitution V); written before the code they check.

**Gate for implementation**: after MG-1075 is implemented and converged in this branch (the journeys drive its panel).

## Phase 1: Setup

- [ ] T001 Add src/gui/focus_recovery.cpp to the mg_gui source list in src/CMakeLists.txt; register test_access_task_paths (tests/gui glob) with RUN_SERIAL TRUE and TIMEOUT 600 in tests/qt/CMakeLists.txt

## Phase 2: Foundational (Qt-free tables)

- [ ] T002 Extend tests/core_standalone/shell_responsive_check.cpp: `criticalControls(Compose)` contains developImport and developAccompany after the header controls (no duplicates); `stateCriticalControls(Compose)` equals {(simpleExportMidi, song_created), (developLockHook, idea_imported), (developAccept, proposal_pending)} and is empty for every other workspace
- [ ] T003 Implement the additions in include/midigenesis/shell/responsive.h and src/shell/responsive.cpp (`struct StateCriticalControl { std::string_view control, state; }`, `stateCriticalControls(Workspace)`)

## Phase 3: User Story 1 - Keyboard-only journeys (P1)

**Independent test**: both paths complete with key events only; each step records focus object and accessible name.

- [ ] T004 [US1] Write the journey part of tests/gui/test_access_task_paths.cpp (Studio 2.0 shell, offscreen, application-wide pointer counter must stay 0; allowed keys: Tab, Shift+Tab, Space, Enter, Escape, Ctrl+Enter, Ctrl+Z, Ctrl+1..Ctrl+5, menu access keys with arrow keys; injected save/export/import path providers): path first_song_export (describe, create, export) and path develop_idea (import, inspector Lock track by Tab from the track selection, Add bass and drums, Accept, Undo); a step whose control is disabled fails with detail "disabled" and is never skipped; per step assert the accessible name equals the visible text without "&" (list: "Tracks of the idea")
- [ ] T005 [US1] Give the context inspector's Lock track and Unlock track buttons Qt::StrongFocus (Tab reachable) and accessible names "Lock track" / "Unlock track" in src/gui/context_inspector.cpp if they lack them

## Phase 4: User Story 2 - Focus never lost (P1)

**Independent test**: five cases end on the documented visible target.

- [ ] T006 [US2] Add the focus-case part to tests/gui/test_access_task_paths.cpp: hidden_by_state (focus Export MIDI, edit the description so it hides -> default button), dialog_closed (with unsaved changes, press the Develop idea panel's Import MIDI idea; the Save/Discard/Cancel question opens; Escape cancels -> focus back on developImport), workspace_switch (Ctrl+2 -> first Tab control of the Edit page), job_finished (focus in description during a compose job -> unchanged), area_folded (focus in a right dock, fold right -> centre editor); after each: focus widget non-null, visible, enabled, inside the active window; never changed while a modal dialog is open
- [ ] T007 [US2] Implement src/gui/focus_recovery.h/.cpp per contracts/focus-recovery.md (queued recovery; targets in order: visible enabled default button of the current page, next visible enabled control after the lost one in the page's FocusNavigator::tabSequence(), the page's centre editor; `lastRecovery()` text)
- [ ] T008 [US2] Install FocusRecovery in src/gui/studio_shell.cpp (`focusRecovery()` accessor), focus the first Tab control of the new page after a workspace switch, and move focus to the centre editor when the folded area holds focus

## Phase 5: User Story 3 - Small window and large text (P2)

**Independent test**: 3 text sizes x 5 workspaces x 2 levels at 1280 x 720, every critical control passes; state-dependent controls checked once their state is reached.

- [ ] T009 [US3] Add the layout part to tests/gui/test_access_task_paths.cpp: for text scale 100/150/200 (QSettings "ui/textScale" set before the window is built), each workspace x level at 1280 x 720 after fitPending() clears: each criticalControls() entry visible, inside the window, unclipped (MG-534 clip scan as in test_responsive_layout), scroll-area controls fully inside the viewport after focus; then reach song_created, idea_imported, proposal_pending in Compose and check stateCriticalControls() the same way; fold and unfold the right area by key and re-check

## Phase 6: User Story 4 - Report (P3)

- [ ] T010 [US4] Write `midigenesis.access_report/1` from tests/gui/test_access_task_paths.cpp to `MG_ACCESS_REPORT` (contracts/access-report.md: journeys, focus_cases, layout cells, fonts with family and point size per text scale, out_of_scope ["windows smaller than 1280x720"], assistive_technology and manual_review "not evaluated") and re-read it to assert every field

## Phase 7: Polish & evidence

- [ ] T011 Build (token) and run targeted tests `^(core\.shell_responsive|test_access_task_paths|test_responsive_layout.*|test_text_scale|test_keyboard_journey|test_focus_traversal|test_accessible_naming|test_first_song_task_path|test_develop_idea_task_path)$` plus `^(governance|docs)\.` with MG_ACCESS_REPORT=build/logs/mg1076-access.json; save as build/logs/r8-ct-1076.log; FR-008: the MG-568/402/535 suites must pass unchanged

## Dependencies

T001 -> T002 -> T003 -> US1 (T004..T005) -> US2 (T006..T008) -> US3 (T009) -> US4 (T010) -> T011.

## Parallel opportunities

- T002 (core table test) and T004 (window test draft) touch different files.
- T005 (inspector) and T007 (focus guard) touch different files.

## Implementation strategy

MVP = US1 + US2 (keyboard journeys and focus recovery); then layout cells and the report.

## Phase 8: Convergence

- [ ] T012 Make the Export MIDI hidden-by-state case deterministic in tests/gui/test_access_task_paths.cpp: hide Export by starting a new compose job outside the button (the brief edit keeps the Created state, so Export never hides), assert it is hidden, and require focus on the documented recovery target (no silent skip) per US2/AC1 (partial)
