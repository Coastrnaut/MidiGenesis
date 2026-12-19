# Implementation Plan: Album panel (MG-1414)

**Branch**: `feat/w1-g027-album` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A Qt Widgets panel (src/gui/album_panel.{h,cpp}) that reads the album head from the album store of the document's
workspace and runs the five studio album commands with the shared, Qt-free command code (`executeRequest` of
mg_studio_cli) on the document's open workspace service and store. mg_gui links mg_studio_cli privately.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets | **Primary Dependencies**: mg_gui, mg_studio_cli, mg_workspace_qt
**Storage**: the project's album store | **Testing**: QTest `test_album_panel` (offscreen), ctest
`gui.album_panel.export_matches_cli`, with the real midigenesis_ws for the CLI side
**Target Platform**: Windows x64 | **Project Type**: desktop app | **Constraints**: no second export path; offline
**Scale/Scope**: albums of up to 16 tracks

## Constitution Check

mg_core stays Qt-free (mg_studio_cli is Qt-free; the panel is in mg_gui). No provider, offline. Transactional album
changes come from the album store (unchanged). Accessible names on every control (FR-005). PASS.

## Project Structure

```text
src/gui/album_panel.h, src/gui/album_panel.cpp
src/gui/CMakeLists.txt            # mg_gui PRIVATE mg_studio_cli
tests/gui/test_album_panel.cpp
tests/qt/CMakeLists.txt           # MG_WS_EXE, MG_ALBUM_SONGS; gui.album_panel.export_matches_cli
```

## Phases

Phase 0 [research.md](research.md); Phase 1 [data-model.md](data-model.md), [contracts/album-panel.md](contracts/album-panel.md),
[quickstart.md](quickstart.md). Constitution check unchanged after design.

## Docking and version notes (2026-12-19, coordinator request)

The AC says the studio window has an album panel, so the panel is docked as `dockAlbum` (View > Panels > Album, bottom
area, Arrange page, Professional level). Every shared surface file changed for it, with its version note:

| File | Change | Version note |
|------|--------|--------------|
| src/gui/studio_shell.cpp | `shellDock(... "dockAlbum" ...)` and `actionShowAlbum` | `// MG-1414` comments at both |
| resources/ux/ia-catalogue.json | item `dock:dockAlbum` (covers `action:actionShowAlbum`, group arrange_sound) | `current` names MG-1414; digest re-pinned in tests/governance/r8/resources_digests.cmake with the earlier value ea49acaa... kept in its note; resources/MANIFEST.json sha updated |
| src/gui/panel_help.cpp | `dock:dockAlbum` empty rule NoWorkspace (the album commands need a song workspace) | `// MG-1414` |
| src/shell/layout.cpp | panel `dockAlbum` (Bottom) and the Arrange workspace list | `// MG-1414` |
| src/shell/levels.cpp | catalogue item list gains `dock:dockAlbum` | `// MG-1414 (G027)` comment line |
| tests/resources/generated/engineering/rounds/round4/panel-reference.md | entry `dock:dockAlbum` | generated (`mg_repo_check panel-reference --write`); version noted here, the file holds no comments |
| tests/resources/generated/engineering/rounds/round4/ux/ia-catalogue.md | IA view row | generated (`mg_repo_check ia-catalogue --write-md`); version noted here |
| tests/fixtures/r8/mg1074/professional_surface_before.txt | lines `action<TAB>actionShowAlbum` and `dock<TAB>dockAlbum` (sorted) | the recorded MG-1074 before-list now also guards the album dock; the file is a plain sorted list, so the note is here and in the commit |

The panel's object names are set with literals at each widget so the UX inventory reads them. When docked the panel takes
the project folder from the open document's workspace folder at each action.

## Plan step (Skill tool, 2026-12-19)

Re-run through `/speckit-plan` with the docking ruling: spec clarification revised and FR-007 added; research.md marks
the old decision superseded; the constitution check still passes (mg_core Qt-free, panel in mg_gui, offline). The
docking table above is the design; contracts, data model and quickstart are otherwise unchanged.
