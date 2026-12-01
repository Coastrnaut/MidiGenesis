# Implementation Plan: MG-405 Multiple windows/monitors

**Branch**: `worktree-agent-af76bc302c08bd6af` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Core (Qt-free): `include/midigenesis/shell/aux_windows.h`, `src/shell/aux_windows.cpp`: `AuxKind {Editor, Analysis}`,
`kMaxAuxPerKind = 2`, ids/labels/action ids (`actionOpenEditorWindow`, `actionOpenAnalysisWindow`),
`auxGeometryKey(kind, slot)` (`shell/aux/<kind>/<slot>`), `AuxRegistry` (open: lowest free slot or `shell.aux.limit`;
close: `shell.aux.unknown`), `placeOnScreens(saved, screens, minW, minH)` (S766: keep while a 64x32 piece of the title
strip is on a work area; else move onto the most-overlapped or the primary monitor, keep the size but fit).

Qt: `src/gui/aux_window.{h,cpp}` `AuxWindow` (top-level, delete on close): Editor = layered roll + piano keyboard +
its own `LayeredRollEditor` over the one document (same edit path and checks), shared selection, layers copied from the
main roll, token theme of the shell; Analysis = summary of the published revision. Each registers a presentation-model
view and detaches on close; geometry saved on close. `StudioShell`: commands through the dispatcher, View menu actions
(`Open &editor window`, `Open anal&ysis window`), registry bookkeeping, status message at the limit, windows closed
with the shell (main window destruction). Closing never touches transport, jobs or the document.

## Technical Context

C++20 /W4 /WX; Qt 6 Widgets. Tests: `core.shell_aux_windows` (registry slots and limits; placement table of at least
8 monitor layouts; ids and keys unique), `test_aux_windows` (RUN_SERIAL; edit in an auxiliary roll is one undo step
visible in the main window; analysis follows the revision; closing during playback keeps the transport state, the
revision and the save state; 10 open/edit/close cycles; limit; views detached; windows close with the main window;
read-only workspace refuses edits). Regression: shell suites, keyboard map, focus traversal, layered roll suites.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| VI Honest claims | Pass (offscreen windows; real monitors owner-pending) |
| Studio 2.0 single source of truth | Pass (windows own no music; one document, one transport) |

## Project Structure

```text
include/midigenesis/shell/aux_windows.h, src/shell/aux_windows.cpp
src/gui/aux_window.{h,cpp}, src/gui/studio_shell.{h,cpp}
tests/core_standalone/shell_aux_windows_check.cpp, tests/gui/test_aux_windows.cpp, tests/shell.cmake
docs/round3/ux/{keyboard.md,capability-map.md,multiple-windows.md}; docs/round3/research/mg-405-multiple-windows.md
sources S766, S767
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
