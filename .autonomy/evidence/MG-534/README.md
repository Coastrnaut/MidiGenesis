# MG-534 DPI scaling - evidence

Worktree agent run, 2026-12-01, on branch commit 34fe5d0a plus the MG-526..534 working tree. Release build and the
Qt-free core preset; no Debug build. Display scale comes from the toolkit scale factor on the offscreen platform
(QT_SCALE_FACTOR). Glyphs come from the Windows font folder, because the offscreen platform ships no fonts.

Files:
- `red-phase.log`: the first run at 100% (before the fix). It found `MainWindow: 1280x800 < 727x1675 (default layout larger than 1280x800)` at the normal font, and 2,060 px at 1.5x. The tallest panels were Models 1,027 px, Provider studio 853, Composer workbench 606 and Composer session 588. An earlier run also reported a tab bar's style-sized scroll arrows (16x24 below a 24x23 hint).
- `test_dpi_scaling_1.txt`, `_1.25.txt`, `_1.5.txt`, `_2.txt`: 9/9 in each run.
  - The device pixel ratio was 1, 1.25, 1.5 and 2, as requested.
  - At the normal font and at 1.5x, 407 controls were judged and 0 were clipped; the window stayed 1280x800.
  - Legacy piano roll: 3 notes were hit and drawn at their positions.
  - Key strip: 3 keys were hit, and the rendered white and black key rows differ at their scaled positions (convergence task T009).
  - Arrangement timeline: 3 markers and 3 lanes were hit, each marker's rendered fill is at its scaled position (convergence task T009), and the clip was drawn at its rectangle.
  - A planted clipped button is reported.
- `ctest-release-targeted.log`: 59/59. Includes the four `test_dpi_scaling*` registrations and `test_studio`, focus traversal, naming, keymap, composer workbench, generator browser and MGL editor.
- `ctest-governance-docs-ux.log`: 74/74. Includes `ux.inventory_drift` (unchanged after the inventory tool learned to look inside the scroll area) and `ux.usability_baseline` (re-recorded).
- `build-release.log`, `core-build-debug.log`, `ctest-core-debug.log`: builds clean; core 303/303.

Changes:
- `src/gui/mainwindow.cpp`: each dock's panel sits in a frameless, non-focusable scroll area with resizable contents. A panel never shrinks below its minimum size; it scrolls inside its dock instead of forcing the window taller than the screen.
- `src/gui/clip_scan.h/.cpp`: the reusable clip scan, also meant for MG-535. It deviates from plan step 1 (convergence task T010) and is stricter: it judges the contents of scroll areas and skips only item-view viewports, because every docked panel now sits in a scroll area that keeps it at its minimum size.
- `src/gui/accessible_naming.cpp` (MG-529 scan): a tab bar's own scroll arrows are parts of the tab bar and are not compared for duplicate names. Small docks now show those arrows in several tab groups.
- `tests/tools/ux_inventory.cpp`: records the panel inside the scroll area, so the inventory is unchanged.
- `tests/gui/test_composer_workbench.cpp`, `test_generator_browser.cpp`, `test_mgl_editor.cpp`: assert that the panel is the scroll area's widget.
- `docs/round3/ux/usability-baseline.json/.md`: re-recorded with `scripts/ux_baseline.py write --runs 10`.
  - In the 1400x900 default window, 9 Composer workbench steps of journey J3 now start scrolled out of view.
  - Before this change they counted as visible only because the window was 1,675 px tall, taller than the screen.
  - Step and gesture counts are unchanged; timings were re-measured.

Sources: S693 (Microsoft High DPI desktop development) and S694 (Microsoft text scaling), both new; S428 (Qt High DPI) and S424 (Qt coordinate system) also inform.

Limitations and owner-pending items (not run, not claimed):
- Real monitors at 125/150/200%.
- Moving the window between monitors of different scale, and changing the scale while the studio runs.
- The real Windows "Make text bigger" setting.
- Font hinting differences on real displays.
- The layered piano roll is not in the default layout, and its files belong to the concurrent MG-530 work.
