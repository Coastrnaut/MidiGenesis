# Implementation Plan: Undo and history actions have distinct names (MG-3815)

**Branch**: `feat/g-workspace-4` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Restore version gets the keys Ctrl+Alt+R, and Undo, Redo and Restore version get one-line descriptions in the menu. The
keyboard reference and the command palette read the menu entries, so they list the new keys by themselves. One test uses
both actions by keyboard and compares the music and the version history.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (mg_gui)
**Primary Dependencies**: existing menu, key map (src/gui/keymap.cpp) and restore (MG-386); no new dependency
**Storage**: none new; versions are written by the existing undo and restore
**Testing**: Qt test `tests/gui/test_history_action_names.cpp` (offscreen), registered as
`backlog.cap_0614.ac04_show_history_action_distinctly`; existing `test_keyboard_action_map`, `test_studio_restore`
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Constraints**: existing names and keys unchanged; the view-history files (src/shell/view_history.cpp) are not touched
**Scale/Scope**: src/gui/mainwindow.cpp (menu only), catalogue data, one guide line, one test

## Constitution Check

- II Qt-free core: no core change. PASS
- Studio 2.0: undo and restore keep using the one workspace service; no version is removed. PASS
- V Proportionate verification: one behaviour test by keyboard. PASS
- Offline: no network. PASS

## Project Structure

```text
src/gui/mainwindow.cpp                                              keys and one-line descriptions in the Edit menu
resources/ux/ia-catalogue.json, tools/repo_check/data/ux/           keys of the catalogue, capability map and inventory
docs/guides/professional.md                                         the keys in the restore section
tests/gui/test_history_action_names.cpp, tests/qt/CMakeLists.txt    test
```

## Complexity Tracking

None.
