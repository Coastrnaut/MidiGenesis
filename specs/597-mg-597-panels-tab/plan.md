# Implementation Plan: Panels tab (MG-597)

**Branch**: `597-mg-597-panels-tab` | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

## Summary

Add a top-level tab bar Studio | Panels to the Studio 2.0 header and a Panels page beside the Studio pages. The Panels
page lists every catalogued panel (from the embedded IA catalogue, MG-596) in its group; opening one moves its dock's
content there (QWidget reparenting keeps state) and leaves a "Show here" placeholder in the dock. Showing a panel from
its page moves it back. Ctrl+Tab (action `actionSwitchStudioPanels`) toggles; Studio docks are hidden while Panels is
in front and restored after.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; **Dependencies**: Qt 6 Widgets (GUI), mg_core catalogue and page model
**Storage**: none (nothing stored); **Testing**: Qt Test offscreen (`test_panels_tab`), core check `core.shell_pages`
**Constraints**: mg_core Qt-free; classic shell untouched; stable object names; opening a panel sends nothing

## Constitution Check

I native toolchain PASS; II offline/deterministic: the tab only reads the embedded catalogue and moves widgets PASS;
III one song workspace, views only PASS; V test-first (red log before implementation) PASS (planned); VI honest: no
usability claims PASS.

## Design

- `src/gui/panels_tab.{h,cpp}` (seam committed with MG-596): `PanelsTab` QWidget `panelsTab` with `panelsTree`
  (groups -> panels, purpose as tooltip/accessible description), `panelsTitle`, `panelsPurpose` ("What it is for"),
  `panelsHelp` ("When you need it"), `panelsShowOnPage`, `panelsStack` (`panelsEmpty` | `panelsHost`). API: `anchor`,
  `findAnchor`, `open`, `returnToPage`, `returnAll`, `currentPanel`, `heldDock`, `holds`; signals `panelOpened`,
  `panelReturned`, `showOnPageRequested`.
- Move: `content = dock->widget()`; `dock->setWidget(placeholder)` (QDockWidget does not delete the old widget);
  content reparented into `panelsHost`. Back: `dock->setWidget(content)`, placeholder deleted. Tab anchors select the
  page of a tab widget inside the content whose `mgTab` or `roleView` property equals the tab id.
- `StudioShell`: header row gets `studioPanelsTabs` (QTabBar, before the page tabs); central `topStack_` holds
  `workspacePages` and the Panels page. `showTopTab(t)`: leaving Studio records open docks and hides them, hides the page
  tabs; returning shows the recorded docks. `fitToWindow` and `applyLayout` do nothing while Panels is in front;
  a workspace change from Panels returns to Studio first. Command `actionSwitchStudioPanels` (dispatcher + View menu
  action, Ctrl+Tab, WindowShortcut). `MainWindow::showPanel` -> shell hook `panelRequestedFromPage(dock)`: returns the
  panel if held and shows Studio. `resetLayout` and the destructor call `returnAll`.
- Catalogue: `area:studioPanelsTabs` current/reachable; `built_features` += MG-597; keyboard.md row; capability rows.

## Tests (oracle = embedded catalogue)

`test_panels_tab`: top tabs + Ctrl+Tab + page keys + F6 present; every catalogued panel anchored with catalogue text;
move keeps the same widget and state, stays across switches, one panel at a time; back via show command, placeholder,
Show on its page; tab anchors; switching keeps song/revision/selection/transport (playing) and page; Studio docks come
back exactly; Reset layout returns panels; anchor seam; classic has none. Regression: shell suites, keyboard
map/journey, accessibility gate, parity, ux/governance/docs.

## Project Structure

```text
specs/597-mg-597-panels-tab/{plan,research,data-model,quickstart}.md, contracts/panels-tab-api.md, tasks.md
src/gui/{panels_tab.*, studio_shell.*, mainwindow.cpp}   tests/gui/test_panels_tab.cpp
```

## Complexity Tracking

None.
