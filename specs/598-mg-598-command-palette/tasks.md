# Tasks: MG-598 Command palette

**Input**: Design documents from `specs/598-mg-598-command-palette/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/palette-catalogue-contract.md

Tests are required (constitution V, test-first with red logs in `.autonomy/evidence/MG-598/`).

## Phase 1: Setup

- [X] T001 Embed docs/round4/ux/ia-catalogue.json into mg_core as `mg::shell::detail::kIaCatalogue` / `kIaCatalogueSize` (configure-time bytes, CMAKE_CONFIGURE_DEPENDS) in src/CMakeLists.txt
- [X] T002 Register `core.shell_palette_catalogue` (tests/core_standalone/shell_palette_catalogue_check.cpp, links mg_core only) and `test_palette_catalogue` (Qt test, RUN_SERIAL, `MG_SOURCE_DIR` definition) in tests/shell.cmake (check how tests/gui tests are added and follow it)

## Phase 2: Foundational (tests first)

- [X] T003 Write the Qt-free core check tests/core_standalone/shell_palette_catalogue_check.cpp: fixture catalogue JSON (two shells, retired item, panel covering a show command, settings action, settings dialog, transient dialog, uncatalogued live command); parse errors (invalid JSON, missing items, item without id/kind -> `shell.catalogue.parse`); `inventoryCommands`; `owner`; builder kinds, categories, descriptions == help verbatim, commandIds, `missing`, `uncatalogued`; description word search score 300; embedded catalogue parses and has 215 items
- [X] T004 Write tests/gui/test_palette_catalogue.cpp (both shells, offscreen): oracle = source-tree catalogue file; embedded text == file; 0 missing inventory commands; description == help for every entry with a catalogueId; every panel item and every non-transient settings action/dialog of the shell has an entry; "Open panel: Approvals" opens the AI composer on Approvals (studio2); installed settings route receives ("keyboard", "action:actionKeyboardShortcuts"); installed panel route receives the catalogue id; row and spoken text contain category, description, keys; no QNetworkAccessManager created and the settings file unchanged by open/search (FR-013)
- [X] T005 Add header-only stubs (declarations) so both tests compile, build, and record red logs in .autonomy/evidence/MG-598/red-core.log and red-gui.log

## Phase 3: User Story 5 - descriptions never drift (P1) and User Story 1 - find and run any command (P1)

- [X] T006 [US5] Implement include/midigenesis/shell/ia_catalogue.h and src/shell/ia_catalogue.cpp (IaItem, IaSection, IaCatalogue::find/owner/inventoryCommands, parseIaCatalogue, embeddedIaCatalogueText, embeddedIaCatalogue)
- [X] T007 [US1] Extend include/midigenesis/shell/palette.h and src/shell/palette.cpp: PaletteKind, new PaletteEntry fields, LiveCommand, CataloguePalette, buildCataloguePalette, isTransientDialog, kScoreDescription and category scoring (MG-401 ranking unchanged otherwise)
- [X] T008 [US1] Extend src/gui/command_palette.cpp/.h: live commands from the key map plus menu QActions not in the map; build with the embedded catalogue; row/spoken text per contract; run Command entries through the dispatcher or QAction; keep `paletteEntries()` (MG-401 layer) unchanged; when the embedded catalogue fails to parse, list live commands and say "Descriptions are unavailable" in the status line
- [X] T009 [US1] Add `CommandPalette* MainWindow::commandPalette()` (lazy, same instance as Ctrl+K) in src/gui/mainwindow.h/.cpp

## Phase 4: User Story 2 - unavailable reasons (P1)

- [X] T010 [US2] Unavailable panel entries carry the route reason; Enter on any unavailable entry shows the reason and runs nothing (src/gui/command_palette.cpp)

## Phase 5: User Story 3 - open any panel (P2)

- [X] T011 [US3] Implement src/gui/palette_routes.h/.cpp: panelUnavailableReason, openPanelDefault (covered command, dock, tab by `mgTab`/`roleView`, covered dock, panel class) and CommandPalette::setPanelRoute/resetRoutes

## Phase 6: User Story 4 - settings by name (P2)

- [X] T012 [US4] openSettingDefault in src/gui/palette_routes.cpp (action -> command; dialog -> action with the same keys; panel -> panel route; section fallback) and CommandPalette::setSettingsRoute

## Phase 7: Polish

- [X] T013 Run green: Release build, `ctest -R "core.shell_palette|test_palette_catalogue|test_command_palette|test_keyboard_journey"`, core Release build and core test; logs in .autonomy/evidence/MG-598/
- [X] T014 [P] Document the palette sources and seams in docs/round4/ux/command-palette.md (entry rules, routes API for MG-597/MG-601, limits)
- [X] T015 Checkpoint: logs in .autonomy/evidence/MG-598/ (source revision first line); summary in the commit message and agent report (no report file) (source revision, commands, counts, limitations)

## Dependencies

T001-T002 -> T003-T005 (red) -> T006 -> T007 -> T008/T009 -> T010 -> T011 -> T012 -> T013 -> T014/T015.
US5 and US1 share the builder; US2-US4 build on the GUI palette.

## Parallel examples

T003 and T004 (different files); T014 alongside T013.

## Implementation strategy

MVP = US5 + US1 (catalogue descriptions, every command reachable); then panels and settings routes.

## Phase 8: Convergence

- [X] T016 Build the Qt-free core in Release (`cmake --preset windows-msvc-core`, `cmake --build --preset windows-msvc-core-release -j 6`) and run `ctest --preset windows-msvc-core-release -R core.shell_palette`; confirm the full Release build passes per plan: Qt-free core proof (partial)
- [X] T017 Record in the commit message and agent report that the unreadable-catalogue status note is untested (the catalogue is embedded at build time; the core check covers parse errors) per Spec Edge Cases (partial)
