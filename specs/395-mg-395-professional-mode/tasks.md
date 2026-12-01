# Tasks: MG-395 Professional mode

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/layout-contract.md](contracts/layout-contract.md)
**Tests**: required (constitution V, test-first). Red phase recorded before implementation.

## Phase 1: Setup

- [X] T001 Register `core.shell_layout` (tests/shell.cmake) and `test_professional_mode` RUN_SERIAL

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/shell_layout_check.cpp (21 unique panels incl. the 16 classic docks; Simple subset of Professional; Professional union = catalog; function groups; distinct `shell/layout/<ws>/<level>` keys; "version 392")
- [X] T003 Write tests/gui/test_professional_mode.cpp (20 level switches with document identity, revision, song text, undo/redo, dirty, selection serial and transport unchanged; default visible docks per workspace x level; every catalogued dock via View > Panels at both levels; edit timeline and lanes only in Professional; save, round trip, restart, reset; Ctrl+Shift+L and header toggle)
- [X] T004 Declare include/midigenesis/shell/layout.h with a stub src/shell/layout.cpp; record the failing core run in .autonomy/evidence/MG-395/red-phase.log

## Phase 3: User Story 1 - switch level without touching the song (P1)

- [X] T005 [US1] Implement layout tables in src/shell/layout.cpp
- [X] T006 [US1] Add `actionToggleLevel` (dispatcher command, Ctrl+Shift+L, View > Profession&al level) and header toggle `levelToggle`; `shell/level` save/restore, in src/gui/studio_shell.{h,cpp}

## Phase 4: User Story 2 - every function available (P1)

- [X] T007 [US2] Create docks `dockTrackManager`, `dockSectionEdit`, `dockHarmonyLane`, `dockMotifLane`, `dockEnergyCurve` and View > Panels commands in src/gui/studio_shell.cpp

## Phase 5: User Story 3 - professional layout per workspace (P1)

- [X] T008 [US3] Apply default/saved layouts on view-state changes; Edit professional parts (`editTimeline`, velocity and expression lanes) in src/gui/studio_shell.cpp

## Phase 6: User Story 4 - configurable layout (P2)

- [X] T009 [US4] Save layout hook in src/gui/mainwindow.cpp (`MainWindow::saveLayout` -> shell); `actionResetLayout` in src/gui/studio_shell.cpp

## Phase 7: Polish

- [X] T010 [P] keyboard.md studio2 rows (level, reset, new panel commands); capability map rows (new docks, toggle, lanes now placed)
- [X] T011 [P] Research note docs/round3/research/professional-mode.md; sources S676, S677; research checks
- [X] T012 Release build, targeted ctest, Qt-free core build + core ctest; logs in .autonomy/evidence/MG-395/

## Dependencies

T001 -> T002-T004 (red) -> US1 (T005-T006) -> US2 (T007) -> US3 (T008) -> US4 (T009) -> Polish.

## Implementation strategy

MVP = US1 + US2 (no new project on switch; every function reachable).
