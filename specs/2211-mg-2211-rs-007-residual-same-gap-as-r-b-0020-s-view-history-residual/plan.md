# Implementation Plan: Back and forward view history (MG-2211)

**Branch**: `feat/g-studio-window-4` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A small Qt-free history class keeps up to 50 views and the current place. The studio shell feeds it when the person has
rested on a view, and two new View menu commands (Alt+Left, Alt+Right) show the earlier or later view by restoring the
active track and the roll's viewport.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets | **Storage**: none added
**Testing**: `mg_core_tests view_history_check` for the rules; `mg_studio_tests test_view_history` ->
`backlog.cap_0570.ac01_back_forward_view_history` (offscreen)
**Constraints**: view state only; no song write; no timer longer than the rest time; the tests never depend on machine speed (they go
back without waiting)

## Constitution Check

- Qt-free core: the history class has no Qt. PASS
- Accessibility: both commands are in the menu with access keys, in the shortcut help and in the command palette. PASS
- No song change: only the viewport and the active track are set. PASS

## Project Structure

```text
include/midigenesis/shell/view_history.h, src/shell/view_history.cpp
src/gui/pianoroll_raster.h/.cpp     # followScrolling(): true while the view follows the playhead
src/gui/studio_shell.h/.cpp         # two actions, rest timer, restore, clear on a new song
tools/repo_check/data/ux/           # keyboard.md and capability-map.md rows
tests/core_standalone/view_history_check.cpp, tests/gui/test_view_history.cpp, registrations
```

See [research.md](research.md), [data-model.md](data-model.md), [contracts/](contracts/), [quickstart.md](quickstart.md).
Post-design constitution check: PASS.
