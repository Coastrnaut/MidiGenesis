# Tasks: MG-599 Panel help and empty states

**Input**: Design documents from `specs/599-mg-599-panel-help-and-empty-states/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/panel-help-contract.md

Tests are required (constitution V, red log in `.autonomy/evidence/MG-599/`).

## Phase 1: Setup

- [X] T001 Register `test_panel_help` (MG_SOURCE_DIR definition, RUN_SERIAL, TIMEOUT 300) in tests/shell.cmake

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/gui/test_panel_help.cpp per contracts/panel-help-contract.md "Test": both shells; every dock (minus MG-399 placeholders) has a header with the owner's catalogue help from the source-tree file; every present tab page selected shows `tab:<dock>/<key>` help; every catalogued panel has exactly one empty rule; empty states with no song (Approvals tab in Studio 2.0, Tracks dock) show a reason and at most one button; Tracks empty state gone with notes; help button focusable, named "Help: <name>", emits helpRequested(id); unknown id -> known()==false, no text; dock widgets still QScrollArea holding their panel
- [X] T003 Add declarations-only src/gui/panel_help.h with stub definitions so the test builds; record red log in .autonomy/evidence/MG-599/red.log

## Phase 3: User Story 1 - every panel says what it is for (P1)

- [X] T004 [US1] Implement PanelHelpHeader (labels `panelHelpText`, `panelHelpTabText`, button `panelHelpButton`, What's-this popup, helpRequested) and PanelScrollArea (viewport top margin strip) in src/gui/panel_help.cpp
- [X] T005 [US1] Create PanelScrollArea in the classic dock helper (src/gui/mainwindow.cpp) and in shellDock (src/gui/studio_shell.cpp); call installPanelHelp at the end of window setup (after the shell is installed)
- [X] T006 [US1] Implement installPanelHelp: owner resolution via IaCatalogue::owner("dock:<name>", shell), skip consolidated placeholders, tab tracking by `mgTab`/`roleView` (currentChanged and show)

## Phase 4: User Story 2 - guided empty states (P1)

- [X] T007 [US2] Implement the empty-rule table (every catalogued panel id; kinds Never, NoWorkspace ("No song workspace is open, so there is nothing to show yet.", New song...), NoNotes ("The song has no notes yet.", Compose...), NoLibrarySongs ("No songs are stored on this computer yet.", New song...); "at most one primary action") and evaluation on StudioDocument::changed/projectOpened, tab change and show; primary button runs the command via runWindowCommand and mirrors its enabled state and reason (src/gui/panel_help.cpp)
- [X] T008 [US2] Confirm WorkspacePanelHost (src/gui/composer_tabs.cpp) needs no change because the header sits outside the panel (confirmed: no change made)

## Phase 5: User Story 3 - no drift (P1) and User Story 4 - reuse (P2)

- [X] T009 [US3] Green run of test_panel_help in both shells; fix gaps
- [X] T010 [US4] Document the component API, installer, empty rules and limits in docs/round4/ux/panel-help.md

## Phase 6: Polish

- [X] T011 Regression: `ctest -R "test_panel_help|test_dock_consolidation|test_responsive_layout|test_composer_workbench|test_generator_browser|test_mgl_editor|test_palette_catalogue|test_command_palette|test_professional_mode|test_simple_mode"`, full Release build, core Release build; logs in .autonomy/evidence/MG-599/

## Dependencies

T001 -> T002/T003 (red) -> T004 -> T005 -> T006 -> T007 (-> T008) -> T009 -> T010 -> T011.

## Parallel examples

T010 alongside T009.

## Implementation strategy

MVP = US1 (help on every panel) + US3 check; then empty states.
