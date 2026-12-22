# Implementation Plan: MG-2584 Extends MG-596 Main window layout redesign

**Branch**: `feat/spec-ahead-6` (spec-ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Five studio-window residuals of MG-596: (1) `defaultPanels(Arrange, Simple)` in src/shell/layout.cpp gains
`instrumentBrowserDock` (already a Simple item in src/shell/levels.cpp, so Simple stays a subset of Professional);
(2) the `workspacePages` QStackedWidget in src/gui/studio_shell.cpp gives non-current pages
`QSizePolicy::Ignored` on page change (the macOS 2026-12-10 recommendation, docs/lab/macos.md option 1) and restores the
page's own policy when it comes to the front; (3) the Edit page's top row (the `editViews` EditTabs tab bar and its
`RollResizeBar` corner widget) gets an overflow "More" button for corner controls that no longer fit; (4) `TrackPanel`
headers in src/gui/editors.cpp elide with an ellipsis via a header that keeps the full name in tooltip and accessible
text; (5) tests name the saved/reset layout cases and the nine `tab:dockCompare/*` views of resources/ux/ia-catalogue.json.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets in src/gui; Qt-free layout table in mg_core (src/shell)
**Primary Dependencies**: StudioShell, StudioPages, EditTabs, RollResizeBar, TrackPanel (QTableWidget), FitLabel pattern, IA catalogue
**Storage**: per-user QSettings layout keys `shell/layout/<workspace>/<level>` (unchanged), `kLayoutVersion` 596 (unchanged)
**Testing**: `core.shell_layout` (tests/shell.cmake, Qt-free), mg_studio_tests `test_studio_pages` slots (tests/qt/CMakeLists.txt), clip scan, `gui.menu_letters_free`
**Target Platform**: Windows record, Linux, macOS (the macOS window minimum is the origin of AC2/AC3)
**Constraints**: offscreen tests, temp settings files, no layout version change, mg_core Qt-free
**Scale/Scope**: four task pages (Create, Edit, Arrange, Review) over five workspaces, 30 docks, nine Compare tabs

## Constitution Check

- I Native toolchains: C++/CMake. PASS
- II Qt-free core: the default table change is in mg_core src/shell without Qt. PASS
- V Proportionate verification: one Qt test file extended, one core check extended, planted faults named. PASS
- Studio rules (accessible keyboard equivalents, non-colour cues): overflow button reachable by Tab/Enter with a spoken name; elided headers keep full names. PASS
Post-design: PASS.

## Project Structure

```text
src/shell/layout.cpp                 # defaultPanels(Arrange, Simple) += instrumentBrowserDock
tests/core_standalone/shell_layout_check.cpp  # names the Simple Arrange default (fault: browser missing)
src/gui/studio_shell.{h,cpp}         # pages_ currentChanged: non-current pages Ignored; Edit top-row overflow "More"
src/gui/roll_resize_bar.{h,cpp}      # exposes its buttons for the overflow menu (actions, names kept)
src/gui/editors.cpp                  # TrackPanel: ElideRight header, header tooltips and accessible text = full names
tests/gui/test_studio_pages.cpp      # slots: simpleArrangeBrowser, pageMinimumFollowsFront, editRowNoOverlap,
                                     # tracksHeaderElided, savedLayoutsRestored, compareViewsNamed
tests/qt/CMakeLists.txt              # backlog.r8_311.ac01..ac05 (+ gui.studio_pages.saved_layouts, gui.studio_pages.compare_views_named)
```

**Structure Decision**: product changes in the shell table and three GUI files; tests beside the MG-596 suite.
"Edit page toolbar" in the spec is the Edit page's top row: the EditTabs tab bar and its corner RollResizeBar (the only
button row on the Edit page; src/gui/studio_shell.cpp:585-600).

## Complexity Tracking

None.

## Estimate and splits

About 3.5 h. Split proposal (spec Notes): MG-2584a layout rules and checks (US1, US2, US4) and MG-2584b label fitting
(US3: overflow and header elision).
