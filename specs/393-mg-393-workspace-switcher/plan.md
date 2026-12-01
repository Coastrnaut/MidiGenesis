# Implementation Plan: MG-393 Workspace switcher

**Branch**: `worktree-agent-ae993ddbb57e86810` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/shell/switcher.h`, `src/shell/switcher.cpp`, mg_core, Qt-free): setting keys
`shell/workspace` / `shell/level`, defaults (Compose, Simple), `restoreWorkspace` / `restoreLevel` (unknown -> default
+ invalid flag; empty = first run), `workspaceDigit` / `workspaceForDigit` (1..5), `workspaceActionId`
("actionWorkspace<Label>").

Qt:
- `MainWindow::Options::shell` ("classic" default | "studio2"); `main.cpp` parses `--shell=<name>` and
  `--shell <name>`; `MainWindow::shellName()`; unknown values start classic with a status message.
- `src/gui/studio_shell.{h,cpp}` `StudioShell` (created at the end of `MainWindow::build()` when studio2; friend of
  MainWindow for the options and editors): takes the classic central split, builds a vertical splitter `studioShell`
  = header `shellHeader` (QTabBar `workspaceTabs`, tab data = workspace id, accessible tab names) + QStackedWidget
  `workspacePages` with five pages: `composePage` (placeholder until MG-394), `editPage` (QTabWidget `editViews`:
  "Layered roll" = PianoKeyboardWidget + LayeredRollWidget + LayeredRollEditor with key audition through
  TransportAuditionOutput, and "Single-track roll" = the classic timeline + roll split), `arrangePage`
  (ArrangementTimelineView), `analyzePage` (song summary + buttons to the Quality/Evaluation panels), `historyPage`
  (current revision and where it is saved, Undo/Redo buttons through the dispatcher, revisions seen this session).
  One SharedSelection and SharedPlayhead shared by the hosted editors; Tracks panel, timeline and roll share the active
  track. Each page attaches one model view and reads on every publish.
- Commands `actionWorkspace<Name>` registered in the dispatcher (view state only); View > Workspaces submenu (W&orkspaces)
  with five checkable actions, Ctrl+1..Ctrl+5, inserted before the keyboard map is built. Tab clicks and keys dispatch
  the same command. Changes after startup save `shell/workspace`; `restoreState()` runs after construction.

## Technical Context

C++20 MSVC /W4 /WX, Qt 6 Widgets. Tests: `core.shell_switcher` (restore table; digits; 125 one-dispatch switches
over 5 sources, notification counts, song view unchanged, views current); `test_workspace_switcher` (classic default
and unknown value; tabs, names, keys; tab click / Ctrl+digit / menu; 15 switches during playback; persistence over
restarts and damaged value; hosted editors and a layered-roll edit as one undo step) RUN_SERIAL. Keyboard map:
`test_keyboard_action_map` gains a studio2 table comparison; docs/round3/ux/keyboard.md gains a "Studio 2.0 shell"
section (classic table unchanged).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| Studio 2.0 one owner / views only | Pass (pages read the shared model; edits through the document) |
| Migration flag, classic default | Pass |
| VI Honest claims | Pass (automated input only; no usability claim) |

## Project Structure

```text
include/midigenesis/shell/switcher.h, src/shell/switcher.cpp
src/gui/studio_shell.{h,cpp}; src/gui/mainwindow.{h,cpp}; src/gui/main.cpp
tests/core_standalone/shell_switcher_check.cpp; tests/shell.cmake; tests/gui/test_workspace_switcher.cpp
tests/gui/test_keyboard_action_map.cpp; docs/round3/ux/keyboard.md; docs/round3/ux/inventory.* (regenerated)
docs/round3/research/workspace-switcher.md; sources S672, S673
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
