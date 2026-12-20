# Tasks: Bring a panel into reach and reset one layout only

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/dock-reach.md](contracts/dock-reach.md)
**Tests**: requested by the spec (SC-003).

## Phase 1: Setup

- [X] T001 Confirm src/gui/*.cpp and tests/gui/test_*.cpp are globbed (src/gui/CMakeLists.txt, tests/qt/CMakeLists.txt), so new files need only a reconfigure

## Phase 2: Foundational

- [X] T002 Create src/gui/dock_reach.h/.cpp with `bool bringDockIntoReach(QMainWindow*, QDockWidget*)`: when the dock floats and its frame geometry intersects no `QScreen::availableGeometry()`, set it docked (`setFloating(false)`; when the window reports no dock area for it, add it on Qt::RightDockWidgetArea) and return true; else return false

## Phase 3: User Story 1 - Get the inspector back after a restored layout (P1)

**Independent test**: slot `inspectorReachableAfterRestore`.

- [X] T003 [US1] Write tests/gui/test_dock_reach.cpp slot `inspectorReachableAfterRestore`: Studio shell window; float `dockInspector`, move it to (-20000, -20000), save the layout, switch page away and back so the saved layout is restored, assert it is still off every screen, call `showPanel("dockInspector")`, assert visible, not floating (or intersecting a screen) and the status text; a floating dock on a screen keeps its position after `showPanel`
- [X] T004 [US1] Call `bringDockIntoReach` in `MainWindow::showPanel` (src/gui/mainwindow.cpp, own MG-1660 block) before show/raise, with the status message "<title> was outside every screen; it is docked in the window again." when it moved the dock

## Phase 4: User Story 2 - Reset one page's layout only (P1)

**Independent test**: slot `resetLeavesOtherLayouts`.

- [X] T005 [US2] Write slot `resetLeavesOtherLayouts` in tests/gui/test_dock_reach.cpp: save layouts on the Compose and Edit pages (and the edit splitter), reset on Compose, assert the Edit layout and edit-splitter values are byte-identical and the Compose layout key is gone; reset on Edit removes the edit-splitter key
- [X] T006 [US2] In `StudioShell::resetLayout` (src/gui/studio_shell.cpp) remove `editSplitterSettingKey(level())` only when `workspace()` is the Edit workspace

## Phase 5: Polish

- [X] T007 Register `backlog.cap_0237.ac04_dock_reachable_reset_isolated` = `mg_studio_tests test_dock_reach inspectorReachableAfterRestore resetLeavesOtherLayouts` (RESOURCE_LOCK qt-offscreen, TIMEOUT 300, offscreen ENVIRONMENT) in tests/qt/CMakeLists.txt
- [ ] T008 Reconfigure, build `mg_studio_tests` through the build token and run `backlog\.cap_0237\.ac04|test_dock_reach|test_responsive_layout|test_panels_tab|test_professional_mode` (offscreen) through the test token; pass

## Dependencies

T001 -> T002 -> US1 (T003, T004) and US2 (T005, T006; independent of US1) -> T007 -> T008. T006 [different file from
T004] can run beside US1.

## Implementation strategy

MVP = US1 + US2 (both P1; one acceptance test covers both).
