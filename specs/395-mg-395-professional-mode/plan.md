# Implementation Plan: MG-395 Professional mode

**Branch**: `worktree-agent-ae993ddbb57e86810` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/shell/layout.h`, `src/shell/layout.cpp`, Qt-free): `PanelInfo {dock, label, area,
shellOnly}`; `panelCatalog()` = the 16 classic docks + 5 shell docks (`dockTrackManager`, `dockSectionEdit`,
`dockHarmonyLane`, `dockMotifLane`, `dockEnergyCurve`); `findPanel`; `centralPage(Workspace)`;
`defaultPanels(Workspace, Level)` (Simple subset of Professional; Professional union = catalog);
`showsProfessionalParts(Level)`; `layoutSettingKey(w, l)` = `shell/layout/<ws>/<level>`; `kLayoutVersion` = 392.

Qt (`StudioShell`):
- Shell docks created in the constructor: TrackManagerPanel (shell-owned TrackLayerModel, reconciled; layersChanged ->
  roll editor setLayers and timeline views), SectionEditPanel, HarmonyLanePanel, MotifLanePanel, EnergyCurvePanel; all
  hidden until a layout shows them.
- Edit page professional parts: a second ArrangementTimelineView `editTimeline` above the layered roll, VelocityLaneWidget
  and ExpressionLaneWidget attached to the roll below it; visible only at the Professional level.
- Level: dispatcher command `actionToggleLevel` (Ctrl+Shift+L, View > Profession&al level, checkable) and a checkable
  header button `levelToggle`; per-user `shell/level` saved after restore.
- Layout application on every view-state change: if `shell/layout/<ws>/<level>` holds a state of `kLayoutVersion`,
  `restoreState`; otherwise show exactly `defaultPanels(ws, level)` among catalogued docks (missing docks skipped).
  `MainWindow::saveLayout()` (View > Save layout) also stores the per-workspace state; View > R&eset layout
  (`actionResetLayout`) removes it and applies the default.
- View > Panels gains `actionShowTrackManager`, `actionShowSectionEdit`, `actionShowHarmonyLane`, `actionShowMotifLane`,
  `actionShowEnergyCurve` (showPanel).

## Technical Context

C++20 MSVC /W4 /WX, Qt 6 Widgets. Tests: `core.shell_layout` (catalog, subset, union, groups, keys, version);
`test_professional_mode` (20 level switches with identity/revision/text/undo/dirty/selection/transport unchanged;
default visible docks per workspace x level; every catalogued dock opens via View > Panels at both levels; lanes and
edit timeline only in Professional; save/round trip/restart/reset of a layout; Ctrl+Shift+L and header toggle)
RUN_SERIAL; keyboard map studio2 table extended; capability rows for new docks and controls.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| Studio 2.0 one owner, no removed feature | Pass (docks are views; every panel reachable) |
| VI Honest claims | Pass |

## Project Structure

```text
include/midigenesis/shell/layout.h, src/shell/layout.cpp
src/gui/studio_shell.{h,cpp}, src/gui/mainwindow.cpp (saveLayout hook)
tests/core_standalone/shell_layout_check.cpp, tests/gui/test_professional_mode.cpp, tests/shell.cmake
docs/round3/ux/keyboard.md, docs/round3/ux/capability-map.md
docs/round3/research/professional-mode.md; sources S676, S677
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
