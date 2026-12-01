# MG-528 Focus traversal - evidence

Worktree agent run, 2026-11-30, on top of MG-527 (commit b39614a). MG-512..MG-526 are pending, and the lead moved this
feature ahead; the divergence is recorded in the spec and plan. Playback, instrument preview and the mixer are
untouched. In `src/gui/mainwindow.*` this feature adds two View commands, the navigator installation and a one-line
`focusNextPrevChild` delegation.

Baseline before the change, observed by inspecting the code (not measured):
- Tab followed construction order, so the editors came before the Tracks panel and rebuilt rows went to the end.
- Text areas swallowed Tab. Tables walked every cell before Tab left them.
- The canvases drew no focus outline, and there was no pane jumping.

Files:
- `red-phase-build.log`: `test_focus_traversal` failed to compile with C1083 (`focus_traversal.h` missing).
- `build-release.log`: full Release build (/W4 /WX), 0 warnings.
- `test_focus_traversal.txt`: 8/8 tests passed.
  - Region order dockTracks > timeline > pianoRoll > dockChords > dockLibrary > dockJobs. It matches the keyboard.md table.
  - A full Tab cycle visits 38 controls and returns to the start. Each region is one contiguous run.
  - F6 cycles the regions and wraps. Shift+F6 reverses. F6 pressed inside a floating panel returns focus to the first region. A closed panel is skipped. The focused control is visible after every Tab move.
  - Window trap scan: 265 focus stops, 0 traps. Every tabbed panel was raised in turn.
  - Dialog trap scan (wizard, extensions, shortcuts): 24 stops, 0 traps.
  - All text areas move focus on Tab, and all item views leave on Tab.
  - Both canvases draw a 2 px highlight outline only while focused.
  - No dialog opened and playback did not start while focus moved.
- `test_keyboard_action_map.txt`: 13/13, including the new rule that a reserved key returns only to its owning command.
- `ctest-release-targeted.log`: 78/78. Covers both new suites, every GUI suite, `studio.startup`, and all `ux.*`,
  `design.*`, `research.*`, `governance.*`, `docs.*` and `policy.*` tests. `ux.inventory_drift` passes after
  regeneration.
- `core-configure.log`, `core-build.log`, `core-ctest.log`: Qt-free core preset; mg_core is unchanged.

The scan found and fixed one real trap. The key editor in the shortcuts dialog (MG-527) recorded Shift+Tab, so the
user could not leave it backwards. It now moves focus on Tab and Shift+Tab, which are reserved keys.

Limitations: everything ran on the offscreen platform at device pixel ratio 1. A real Windows desktop, Narrator and
high-DPI scaling were not exercised (MG-540). Outline contrast is not measured (MG-533). Floating panels are excluded
from regions and keep Qt's per-window Tab order. Automation is not user research.

Post-merge (main 5895357, merge 8241aa4): `post-merge/ctest-release-targeted.log` is the 89/89 run taken with MG-529 on top. The run before the merge commit was recorded showed governance stale-source failures, because the merge was still uncommitted. It is superseded.
