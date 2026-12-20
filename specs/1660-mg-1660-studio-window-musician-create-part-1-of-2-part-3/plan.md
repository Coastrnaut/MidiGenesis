# Implementation Plan: Bring a panel into reach and reset one layout only

**Branch**: `feat/g-studio-window` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A new small GUI helper `bringDockIntoReach(QMainWindow*, QDockWidget*)` (src/gui/dock_reach.*; its usable screen areas can be replaced by tests to simulate a monitor that is gone) docks a floating dock
whose frame intersects no screen's available geometry (back to its last dock area, or the right side when it has
none) and reports whether it moved it. `MainWindow::showPanel` calls it right before `show()/raise()` (one line in its
own MG-1660 block). `StudioShell::resetLayout` removes the edit-splitter key only when the current workspace is Edit.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets
**Primary Dependencies**: `src/gui/mainwindow.cpp` (showPanel), `src/gui/studio_shell.cpp` (resetLayout),
`midigenesis/shell/layout.h` and `responsive.h` (setting keys)
**Storage**: per-user settings (layout, fold and edit-splitter keys); unchanged format
**Testing**: new `tests/gui/test_dock_reach.cpp`; `backlog.cap_0237.ac04_dock_reachable_reset_isolated` =
`mg_studio_tests test_dock_reach inspectorReachableAfterRestore resetLeavesOtherLayouts` (offscreen, timeout 300)
**Target Platform**: Windows x64 (Linux, macOS development builds)
**Constraints**: no new QAction (no catalogue change); additive edits in mainwindow.cpp.

## Constitution Check

- No song change, no network, no core change. Pass.
- Accessibility (panels reachable by keyboard commands): improved. Pass.
- Proportionate verification: one offscreen test file with two slots. Pass.

## Project Structure

```text
src/gui/dock_reach.h/.cpp           # bringDockIntoReach
src/gui/mainwindow.cpp              # showPanel calls it
src/gui/studio_shell.cpp            # resetLayout: edit-splitter key only on the Edit page
tests/gui/test_dock_reach.cpp       # two slots
tests/qt/CMakeLists.txt             # registers the acceptance test
```

## Complexity Tracking

None. Post-design re-check: unchanged, all pass.
