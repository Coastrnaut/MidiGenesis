# Implementation Plan: MG-3030 No studio panel left undocked

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

(a) A new mg_repo_check subcommand `panels-docked` (tools/repo_check/checks/panels_docked.cpp, registered with `MG_REPO_CHECK` as temp_cleanup.cpp does) reads src/gui: it fails on a header comment containing "not docked yet" (any case) and on a `class <Name>Panel` declared in src/gui that no other src/gui .cpp builds (`new <Name>Panel(`, `make_unique<<Name>Panel>`, `make_shared<<Name>Panel>`). A `--self-test` runs two planted trees. Registered in a new tests/repo_check/batches/mg-3030.cmake. The 34 out-of-date notes are rewritten. (b) BoundaryCadencePanel and PunchJoinPanel are docked in StudioShell following the MG-1414 album dock: `shellDock(...)` in src/gui/studio_shell.cpp, a row in the panel layout list (src/shell/layout.cpp:10-30) and the professional list (layout.cpp:72), the catalogue item list (src/shell/levels.cpp:66-80), the empty-state table (src/gui/panel_help.cpp:205-222), and two entries in resources/ux/ia-catalogue.json, with the generated catalogue and panel reference pages regenerated.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets (studio); mg_repo_check (Qt-free tool)
**Primary Dependencies**: `BoundaryCadencePanel(StudioDocument*)` with `barRequested(int)` (src/gui/boundary_cadence_panel.h); `PunchJoinPanel(StudioDocument*)` with `setScope(StableId, Tick, Tick)` (src/gui/punch_join_panel.h); `shellDock` and the dock block at studio_shell.cpp:980-1055 (Harmony lane dock 982, Section inspector 980, Region locks 1049); the shared selection used by the Section inspector; `catalogueItems()` (src/shell/levels.cpp:66); the layout panel list (src/shell/layout.cpp:10-30) and professional list (72); panel help kinds (src/gui/panel_help.cpp:205-222); ia-catalogue checks (tools/repo_check/checks/ia_catalogue.cpp, governance.ia_catalogue in tests/repo_check/batches/r6-268.cmake) and the panel reference (panel_reference.cpp, docs.panel_reference in r6-279.cmake); ux.capability_map (r6-268.cmake)
**Testing**: governance.panels_docked and governance.panels_docked_selftest (new); a GUI test slot for the two docks (offscreen); the existing layout, level, catalogue, panel-help and capability-map tests
**Constraints**: read-only panels; saved layouts without the new docks keep them hidden; no menu-letter clash; no allow-list in the check
**Scale/Scope**: about 3.5 h; split 3030a (check, notes) / 3030b (docks)

## Constitution Check

- C++ tooling only (a mg_repo_check subcommand, no new script): PASS
- Accessible names, keyboard reach and empty states for the new docks: PASS
- Generated docs regenerated, not hand-edited: PASS
Re-check after design: PASS.

## Project Structure

```text
tools/repo_check/checks/panels_docked.cpp           # new subcommand + self-test
tests/repo_check/batches/mg-3030.cmake              # new: two registrations
src/gui/*.h (34 headers)                            # note text only
src/gui/studio_shell.cpp                            # two docks
src/shell/layout.cpp, src/shell/levels.cpp          # panel lists
src/gui/panel_help.cpp                              # empty-state rows
resources/ux/ia-catalogue.json                      # two entries
tests/resources/generated/engineering/rounds/round4/{ux/ia-catalogue.md,panel-reference.md}  # regenerated
tests/gui/test_studio_docks_mg3030.cpp              # new GUI slot
```

**Structure Decision**: one check file and one batch file, as other mg-* checks; docks next to their neighbours in the existing dock block.

## Complexity Tracking

None.
