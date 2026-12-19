# Tasks: Album panel (MG-1414)

**Input**: spec.md, plan.md, contracts/album-panel.md. **Tests**: requested (the AC test).

## Phase 1: Setup

- [x] T001 Link mg_studio_cli privately into mg_gui in src/gui/CMakeLists.txt

## Phase 2: User Story 1 - build and export from the panel (P1)

- [x] T002 [US1] AlbumPanel widget (track list, inputs, five actions, result line, accessible names, refresh on document change) in src/gui/album_panel.h and src/gui/album_panel.cpp
- [x] T003 [US1] Actions run `album create|add-track|order|check|export` through the shared studio command code on the document's workspace in src/gui/album_panel.cpp
- [x] T004 [US1] GUI test tests/gui/test_album_panel.cpp (create, two tracks in order, order, check, export, refused export, CLI export compared) and ctest `gui.album_panel.export_matches_cli` with MG_WS_EXE and MG_ALBUM_SONGS in tests/qt/CMakeLists.txt

## Phase 3: Polish

- [x] T005 Build and run `gui.album_panel.export_matches_cli` offscreen

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005.

## Converge (2026-12-19)

Codebase checked against spec, plan and tasks after the build: every task is implemented, no new tasks. Built
targets mg_core_tests, midigenesis_ws, mg_studio_tests (agent-ninja-release). Test result: gui.album_panel.export_matches_cli passed (offscreen); the panel is not docked (decision D1 in analysis.md).
