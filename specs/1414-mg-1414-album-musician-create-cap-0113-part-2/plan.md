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
