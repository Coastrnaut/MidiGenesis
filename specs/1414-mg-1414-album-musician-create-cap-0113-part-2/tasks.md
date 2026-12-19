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

## Phase 4: Docking (FR-007, added by the Skill tasks step 2026-12-19)

- [x] T006 [US1] Dock the panel as `dockAlbum` (bottom area) and add View > Panels > Album (`actionShowAlbum`) in src/gui/studio_shell.cpp; the docked panel uses the document's workspace folder (src/gui/album_panel.cpp, src/gui/album_panel.h)
- [x] T007 [US1] IA catalogue item `dock:dockAlbum` in resources/ux/ia-catalogue.json; re-pin its digest in tests/governance/r8/resources_digests.cmake (earlier value kept in the note) and resources/MANIFEST.json
- [x] T008 [P] [US1] Panel help rule in src/gui/panel_help.cpp, layout entry and Arrange list in src/shell/layout.cpp, catalogue item list in src/shell/levels.cpp, each with an MG-1414 note
- [x] T009 [US1] Object names set with literals in src/gui/album_panel.cpp so the UX inventory reads them (mg_repo_check ia-catalogue: 0 defects)
- [x] T010 [US1] Regenerate tests/resources/generated/engineering/rounds/round4/panel-reference.md and ux/ia-catalogue.md with mg_repo_check (`panel-reference --write`, `ia-catalogue --write-md`)
- [x] T011 [US1] Add `action<TAB>actionShowAlbum` and `dock<TAB>dockAlbum` to tests/fixtures/r8/mg1074/professional_surface_before.txt (sorted); version notes in plan.md
- [x] T012 Build mg_studio_tests and mg_repo_check; run the panel and IA tests the docking touches (gui panel help, levels, panels tab, palette catalogue, first-song task path, docs.panel_reference, docs.ia_catalogue_view, governance.r8_resources_digests) with `gui.album_panel.export_matches_cli`

## Implement step (Skill tool, 2026-12-19)

Re-run through `/speckit-implement`: checklists pass (panel 18/18, requirements all ticked). T012 ran: reconfigure
(the embedded IA catalogue is generated at configure), build mg_core_tests, midigenesis, midigenesis_ws, mg_repo_check and
mg_studio_tests; 32 tests (build/g027-tests2.txt): 31 passed, core.shell_layout failed on its panel count (26), updated
to 27 with a note and passed on rerun. All tasks done.

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005.

## Converge (2026-12-19)

Codebase checked against spec, plan and tasks after the build: every task is implemented, no new tasks. Built
targets mg_core_tests, midigenesis_ws, mg_studio_tests (agent-ninja-release). Test result: gui.album_panel.export_matches_cli passed (offscreen); the panel is not docked (decision D1 in analysis.md).
