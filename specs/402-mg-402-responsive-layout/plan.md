# Implementation Plan: MG-402 Responsive layout

**Branch**: `worktree-agent-af76bc302c08bd6af` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/shell/responsive.h`, `src/shell/responsive.cpp`, Qt-free): the 1280x720 viewport and
960x420 centre minimum as constants (MG-403 revision); the fold state of the three panel areas (`FoldState`, per area: folded by the
user or automatically, and the docks that were visible and in front) with a versioned text encoding and settings key
`shell/fold/<workspace>/<level>`; the automatic fold and unfold planner (`autoFoldPlan`, `autoUnfoldPlan`: fold
the bottom area while the height is short, then right and left while the width is short; skip pinned areas; unfold only automatic folds in reverse order when they fit); the critical
control table per workspace (`criticalControls`); the fold command table (ids, labels, keys).

Qt:
- `StudioShell` Edit page: the arrangement strip, the roll row and the two lanes in one vertical `QSplitter`
  (`editSplitter`; the roll row `rollRow` not collapsible and keeping its own minimum size; the 960x420 centre
  minimum is the automatic-fold threshold for the whole centre, not a widget minimum); sizes saved per level
  (`shell/editSplitter/<level>`, `saveState`); unreadable state ignored (S760: `restoreState` only checks format and
  version); Reset layout also resets the sizes.
- `StudioShell` fold commands `actionFoldLeft`, `actionFoldRight`, `actionFoldBottom` (Ctrl+F7/F8/F9) and
  `actionFocusEditor` (Ctrl+F11) through the shared dispatcher, in View > Panel areas, checkable; folding hides the
  docks of the area remembering which were visible and in front; unfolding shows exactly those and raises the front
  ones. Fold state saved with the layout per workspace and level; `MainWindow::showPanel` on a folded area unfolds
  it.
- Automatic fold on window resize (event filter on the window; debounced single shot) through the core planner;
  status bar message names the folded areas; never touches user folds.
- Capture mode: `test_responsive_layout` writes window renders to `MG_CAPTURE_DIR` when set (run on the Windows
  platform for the real-host screenshots, `.autonomy/evidence/MG-402/screenshots/`, actual logical size in the file names).
- Header (found by the red phase: the header alone needed 1213 px): the transport on its own row (`transportRow`),
  secondary labels as `FitLabel` (elide, whole text kept as spoken name and tooltip; the clip scan treats them like
  eliding tab bars), shell docks in frameless scroll areas (as MG-534 for the classic docks).

## Technical Context

**Language/Version**: C++20 MSVC /W4 /WX; Qt 6 Widgets (GUI only).
**Primary Dependencies**: existing shell (MG-392..MG-401), `clip_scan` (MG-534).
**Storage**: QSettings view preferences only (per user); never the song or workspace database.
**Testing**: `core.shell_responsive` (constants via static_assert; encode/decode round trip and 200 random states;
corrupted text rejected; planner table and 1,000 random windows against a brute-force reference; critical table
covers every workspace; fold keys unique and not in the reserved set). `test_responsive_layout` (Qt, RUN_SERIAL; run
at QT_SCALE_FACTOR 1, 1.5 and 2 as `test_responsive_layout`, `_150`, `_200`): every workspace x level at 1280x720
logical: every critical control visible, inside the window, not clipped; window minimum <= 1280x720; visible docks
pass the clip scan; fold/unfold each area restores the same panel set; song revision unchanged; splitter sizes saved
and restored, roll not collapsible; auto-fold on a 1000x600 window and unfold on 1600x900; capture mode.
**Target Platform**: Windows x64.
**Performance Goals**: fold/unfold and resize handling on the UI thread only, no I/O beyond one settings write.
**Constraints**: core Qt-free; no change to the classic shell (only `showPanel` unfolding when a shell exists).
**Scale/Scope**: 5 workspaces x 2 levels x 3 scales.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free core | Pass (policy in mg_core, no Qt include) |
| V Test-first | Pass (red phase recorded before implementation) |
| VI Honest claims | Pass (toolkit scale, window renders labelled; real monitors owner-pending) |
| VII Privacy | Pass (view preferences only, no song data, no paths) |
| Studio 2.0 human control | Pass (no song change; folding never stops playback or tasks) |

## Project Structure

```text
include/midigenesis/shell/responsive.h, src/shell/responsive.cpp
src/gui/studio_shell.{h,cpp}, src/gui/mainwindow.cpp (showPanel unfold hook)
tests/core_standalone/shell_responsive_check.cpp, tests/gui/test_responsive_layout.cpp, tests/shell.cmake
docs/round3/ux/keyboard.md, capability-map.md, inventory (regenerated), responsive-layout.md, screenshots/mg-402-*
docs/round3/research/mg-402-responsive-layout.md; sources S760, S761
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
