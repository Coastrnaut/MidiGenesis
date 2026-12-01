# Tasks: MG-393 Workspace switcher

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/switcher-contract.md](contracts/switcher-contract.md)
**Tests**: required (constitution V, test-first). Red phase recorded before implementation.

## Phase 1: Setup

- [X] T001 Add `MainWindow::Options::shell` ("classic" default) and `shellName()` in src/gui/mainwindow.h; parse `--shell=<name>` / `--shell <name>` in src/gui/main.cpp

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/shell_switcher_check.cpp (restore table incl. "unknown -> compose + invalid flag; empty = first run"; digits 1..5; action ids; 125 one-dispatch switches x 5 sources with notification counts and unchanged song view) and register `core.shell_switcher` in tests/shell.cmake
- [X] T003 Write tests/gui/test_workspace_switcher.cpp (classic default and unknown value; five tabs, spoken names, Ctrl+1..Ctrl+5; tab click / key / menu; 15 switches during playback; restart persistence and damaged value; hosted editors and one layered-roll edit as one undo step); mark it RUN_SERIAL in tests/shell.cmake
- [X] T004 Declare include/midigenesis/shell/switcher.h with stub src/shell/switcher.cpp and record the failing core run in .autonomy/evidence/MG-393/red-phase.log

## Phase 3: User Story 1 - one interaction (P1)

- [X] T005 [US1] Implement src/shell/switcher.cpp (restore, digits, action ids)
- [X] T006 [US1] Implement src/gui/studio_shell.{h,cpp}: header with QTabBar `workspaceTabs`, QStackedWidget `workspacePages` with five pages, dispatcher commands `actionWorkspace<Name>`, View > W&orkspaces menu (checkable, Ctrl+1..Ctrl+5), status text
- [X] T007 [US1] Create the shell at the end of `MainWindow::build()` when `shell == "studio2"`, call `installMenus()` before the keyboard map, `restoreState()` after construction, in src/gui/mainwindow.cpp

## Phase 4: User Story 2 - shared song, selection, transport (P1)

- [X] T008 [US2] Attach one model view per page and read on every publish; Analyze summary and History revision/undo/redo/revisions list in src/gui/studio_shell.cpp; switching touches only view state

## Phase 5: User Story 3 - persisted selection (P2)

- [X] T009 [US3] Save `shell/workspace` on each change after restore; restore with fallback message in src/gui/studio_shell.cpp

## Phase 6: User Story 4 - hosted editors (P2)

- [X] T010 [US4] Edit page: layered roll + piano keyboard + LayeredRollEditor (shared selection, key audition via TransportAuditionOutput, active track from Tracks panel and timeline) and the classic timeline + roll tab; Arrange page: ArrangementTimelineView with shared selection and playhead, in src/gui/studio_shell.cpp

## Phase 7: Polish

- [X] T011 [P] docs/round3/ux/keyboard.md "Studio 2.0 shell" table and tests/gui/test_keyboard_action_map.cpp studio2 comparison
- [X] T012 [P] Capability map rows for the new named shell controls (docs/round3/ux/capability-map.md); regenerate/check the UX inventory
- [X] T013 [P] Research note docs/round3/research/workspace-switcher.md; sources S672, S673 (sources.json, source-register.md, research-review.md); research checks
- [X] T014 Release build, targeted ctest, Qt-free core build + core ctest; logs in .autonomy/evidence/MG-393/

## Dependencies

T001 -> T002-T004 (red) -> US1 (T005-T007) -> US2 (T008) -> US3 (T009) -> US4 (T010) -> Polish. T011-T013 parallel.

## Implementation strategy

MVP = US1 + US2 (switch in one interaction without disturbing the song or transport).
