# Tasks: MG-402 Responsive layout

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/responsive-contract.md](contracts/responsive-contract.md), [data-model.md](data-model.md)
**Tests**: required (constitution V, test-first). Red phase recorded before implementation.

## Phase 1: Setup

- [X] T001 Merge main with MG-397..MG-401 (project header, inspector, dock consolidation, notifications, palette) and record the header control object names for the critical table in specs/402-mg-402-responsive-layout/contracts/responsive-contract.md
- [X] T002 Register `core.shell_responsive` in tests/shell.cmake and `test_responsive_layout` (+ `_150`, `_200` with QT_SCALE_FACTOR 1.5 and 2, offscreen) RUN_SERIAL

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/shell_responsive_check.cpp: static_assert constants 1280x720 and 800x360 (centre minimum revised in T007, see spec Clarifications); fold text round trip ("v1;left=u:dockA,dockB/dockA;right=;bottom=a:dockQuality/dockQuality") and 200 random states; malformed/unknown-version text -> no folds; planner table plus 1,000 random windows vs brute force (fold the bottom area while the height is short, then right and left while the width is short; pinned areas never; unfold only automatic folds, reverse order, when they fit; user folds untouched); critical table non-empty for every workspace with the header controls; fold keys unique, not reserved, not in the MG-527 window keys
- [X] T004 Write tests/gui/test_responsive_layout.cpp: per workspace x level at 1280x720 logical, critical controls visible, inside the window, not clipped (clip scan), window minimum <= 1280x720, visible docks clip-free; fold/unfold of each area restores the same visible and front sets; Focus on editor; showPanel unfolds; revision and transport state (owner, play state) unchanged; splitter roll not collapsible, sizes saved/restored, corrupt state ignored, Reset layout; auto-fold on a narrow window and unfold on a wide one without touching user folds; an area brought back after an automatic fold stays (pinned); capture mode
- [X] T005 Declare include/midigenesis/shell/responsive.h with stub src/shell/responsive.cpp; record failing run in .autonomy/evidence/MG-402/red-phase.log

## Phase 3: User Story 1 - critical controls fit 1280x720 (P1)

- [X] T006 [US1] Implement constants, critical table and fold planner in src/shell/responsive.cpp
- [X] T007 [US1] Fix any shell control that fails at 1280x720 x 100/150/200% in src/gui/studio_shell.cpp (and the header widgets it hosts), automatic fold on window resize with a status message; header: transport on its own row, eliding secondary labels (FitLabel), shell docks in scroll areas

## Phase 4: User Story 2 - Edit page splitter (P1)

- [X] T008 [US2] Replace the Edit page column with `editSplitter` in src/gui/studio_shell.cpp; roll row not collapsible; sizes per level `shell/editSplitter/<level>`; Reset layout resets them

## Phase 5: User Story 3 - fold panel areas (P1)

- [X] T009 [US3] Implement fold encoding in src/shell/responsive.cpp and the commands `actionFoldLeft/Right/Bottom`, `actionFocusEditor` (Ctrl+F7/F8/F9/F11) in View > Panel areas in src/gui/studio_shell.cpp; fold state per workspace and level `shell/fold/<workspace>/<level>`
- [X] T010 [US3] `MainWindow::showPanel` unfolds a folded area in src/gui/mainwindow.cpp

## Phase 6: User Story 4 - real-host screenshots (P2)

- [X] T011 [US4] Run the capture mode on the Windows platform at scale 1, 1.5 and 2; store the renders in .autonomy/evidence/MG-402/screenshots/ (actual logical size in each file name); describe them in docs/round3/ux/responsive-layout.md

## Phase 7: Polish

- [X] T012 [P] keyboard.md rows for the four commands; capability-map rows; inventory regenerated (scripts/ux_gui_inventory.py)
- [X] T013 [P] Research note docs/round3/research/mg-402-responsive-layout.md; sources S760, S761 in docs/research/sources.json and source-register.md; `python -I scripts/research_check.py`
- [X] T014 Release build, targeted ctest incl. shell, keyboard-map, DPI and focus regressions, Qt-free core build + core ctest; logs in .autonomy/evidence/MG-402/

## Dependencies

T001 -> T002-T005 (red) -> US1 (T006-T007) -> US2 (T008) -> US3 (T009-T010) -> US4 (T011) -> Polish.

## Implementation strategy

MVP = US1 (acceptance). US2/US3 add the controls; US4 the evidence.

## Phase 8: Convergence

- [X] T015 Check the song revision before and after the Edit splitter moves and restores in tests/gui/test_responsive_layout.cpp per SC-003 (partial)
- [X] T016 Check that an eliding header label keeps its whole text as text and tooltip while drawn elided (FitLabel) in tests/gui/test_responsive_layout.cpp per plan: header decision (partial)
