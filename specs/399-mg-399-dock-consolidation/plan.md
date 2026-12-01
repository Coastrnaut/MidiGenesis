# Implementation Plan: MG-399 Dock consolidation

**Branch**: `worktree-agent-ade5b958be22aaf8b` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

The Studio 2.0 shell moves the existing Models and Provider studio widgets into one dock "AI providers" (tabs Setup,
Provider studio) and the Composer session and Composer workbench widgets into one dock "AI composer" (tabs Session,
Workbench). The four old docks remain objects with a placeholder label and are never shown in studio2; every request to
show one (View > Panels commands, `MainWindow::showPanel`) is redirected to the merged dock and tab. In the Setup tab
the four Models controls proven identical to Provider studio controls (accounts list, switch account, key file path,
load key file) are hidden; the three look-alike pairs with different meaning stay visible with distinct labels. The
classic window is unchanged.

Source review (2026-12-01): `ProviderStudio::switchAccount` and `ProviderStudio::loadKeyFile` call
`ModelManager::switchAccount` / `ModelManager::loadKeyFile` and show the ModelManager's account list and key-file path,
so `claudeAccounts`/`switchAccount`/`keyFilePath`/`loadKeyFile` duplicate `studioAccounts`/`studioSwitchAccount`/
`studioKeyFilePath`/`studioLoadKeyFile`. `providerMaxRequests` (ProviderSettings limit, per session, used by the
consent check of Compose with provider) and `studioMaxRequests` (StudioProviderPrefs budget), `providerMaxTokens`
(maximum output tokens per request) and `studioMaxTokens` (session token budget), `providerStatus` (Models gate
status) and `studioStatus` (mode summary) store or show different things: kept.

Core (`include/midigenesis/shell/consolidation.h`, `src/shell/consolidation.cpp`, mg_core):
- `struct MergedPanel {dock, label, tabs}`; `struct ConsolidatedDock {oldDock, mergedDock, tab, showCommand}`;
  `struct DuplicatePair {kept, twin, hidden, evidence}`; `mergedPanels()`, `consolidatedDocks()`,
  `duplicatePairs()`, `redirectFor(oldDock)`.
- `layout.cpp`: catalog replaces dockModels, dockProviderStudio, dockComposerSession, dockComposerWorkbench by
  dockProviders ("AI providers", Right) and dockComposer ("AI composer", Right), both shell-only; Compose Professional
  default uses them; `kLayoutVersion` bumped.

Qt:
- StudioShell::consolidateDocks(): creates the two docks with QTabWidgets (`providersTabs`, `composerTabs`), moves the
  widgets (`QDockWidget::widget()` -> tab; old dock gets a placeholder QLabel "Moved to AI providers > Setup"), hides
  the old docks and the 4 hidden twins (`setVisible(false)` on the Models widgets and their row labels); installs a
  panel redirect in MainWindow (`setPanelRedirect(std::function<bool(const QString&)>)`, consulted first by
  `showPanel`). The menu actions keep their ids and keys.

## Technical Context

C++20 MSVC /W4 /WX, Qt 6 Widgets. Tests: `core.shell_consolidation` (table integrity: each old dock maps to an
existing merged tab, each command id unique, hidden pairs list evidence, kept pairs list a reason; catalog has no old
dock; Professional union covers the catalog); `core.shell_layout` updated; `test_dock_consolidation` (studio2: merged
docks exist, hold the same widget objects as `w.models()` / `w.providerStudio()` / `w.composerSession()` /
`w.composerWorkbench()`, old docks never visible after switching all workspaces and levels; 4 View > Panels commands open
the matching tab with focus inside; showPanel redirect; parity: hidden twin vs kept control change the same state
(account pool active account; provider settings key-file path); kept pairs both visible; capability-map objects of the
old docks reachable; classic window: 16 docks, the four old docks hold their widgets; no QNetworkAccessManager)
RUN_SERIAL. Regression: classic keyboard map, focus traversal, accessible naming, provider studio, composer workbench,
composer session, professional mode, workspace switcher.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core / offline | Pass (table in mg_core; no provider contacted) |
| V Test-first | Pass |
| VI Honest claims | Pass (only parity-proven duplicates hidden) |
| Preserve functionality | Pass (classic unchanged; studio2 keeps every capability and command) |

## Project Structure

```text
include/midigenesis/shell/consolidation.h, src/shell/consolidation.cpp, src/shell/layout.cpp, include/.../layout.h
src/gui/studio_shell.{h,cpp}, src/gui/mainwindow.{h,cpp} (panel redirect)
tests/core_standalone/shell_consolidation_check.cpp, tests/core_standalone/shell_layout_check.cpp,
tests/gui/test_dock_consolidation.cpp, tests/shell.cmake
docs/round3/ux/capability-map.md (duplicate section + new rows), keyboard.md, inventory (regenerated)
docs/round3/research/dock-consolidation.md; source S723
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
