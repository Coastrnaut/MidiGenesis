---
description: "Task list for MG-2789 command palette history, focus on open and real panel opening"
---

# Tasks: MG-2789 Command palette history, focus on open, real panel opening

**Input**: Design documents from `specs/2789-mg-2789-extends-mg-598-command-palette/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/palette-history-contract.md
**Tests**: requested by the spec (FR-008, FR-009, SC-001..SC-005).

## Phase 1: Setup

- [X] T001 Keep `specs/2789-mg-2789-extends-mg-598-command-palette/RESUME.md` current while the feature is in progress (delete it in the last commit)

## Phase 2: Foundational (Qt-free history)

- [X] T002 Add `PaletteHistory` (recent "most recent first, unique, at most 10 (`kPaletteRecentCap`)"; uses "count 1..9999 (`kPaletteUseCap`); at most 200 ids (`kPaletteUseIdCap`, lowest count dropped, ties by id)"), `recordPaletteUse`, `encodePaletteHistory`, `decodePaletteHistory`, `isPaletteHistoryId` and the overload `searchPalette(entries, query, history)` to include/midigenesis/shell/palette.h; update the header comment "Nothing is stored"
- [X] T003 Implement them in src/shell/palette.cpp per contracts/palette-history-contract.md (format `v1;r=<ids>;u=<id>:<n>,...`; invalid input decodes to an empty history; ids outside `[A-Za-z0-9_:/.-]` never recorded)

## Phase 3: User Story 1 - Recent and frequent commands first (P1)

**Independent test**: backlog.r8_516.ac01 and backlog.r8_516.ac01_core

- [X] T004 [P] [US1] Qt-free check tests/core_standalone/shell_palette_history_check.cpp: empty history equals MG-401 order; recent order for empty query; use count tie-break only after score; caps; round trip; corrupt values decode empty; prints "shell_palette_history_check: OK"
- [X] T005 [US1] Register `backlog.r8_516.ac01_core` in tests/shell.cmake (mg_test_program in mg_core_tests, PASS_REGULAR_EXPRESSION)
- [X] T006 [US1] src/gui/command_palette.{h,cpp}: load the history from the window's settings key `palette/history` at open(), rank with it in filter(), record and save it in runSelected() only when the run reports success
- [X] T007 [US1] tests/gui/test_command_palette.cpp case `historyRanksRecentAndPersists`: run two entries, reopen, empty-query order starts with them; new window with the same settings file keeps it; Escape-only leaves settings bytes unchanged; corrupt value tolerated
- [X] T008 [US1] Register `backlog.r8_516.ac01` in tests/qt/CMakeLists.txt (offscreen, timeout, resource lock like the neighbouring palette tests)

## Phase 4: User Story 2 - Opened panel gets focus, song intact (P1)

- [X] T009 [US2] src/gui/palette_routes.{h,cpp}: `panelWidget(w, item)` with the same resolution as resolvePanel (hub view, dock, tab page, class widget)
- [X] T010 [US2] src/gui/command_palette.cpp: after a successful Panel run, focus the first focusable descendant of panelWidget (or the widget itself) instead of restoring the previous focus; Command and Setting entries keep MG-598 focus behaviour
- [X] T011 [US2] tests/gui/test_command_palette.cpp case `panelOpenFocusesPanelSongIntact`: focus inside Track mixer after "Open panel: Track mixer"; song MGL text and revision unchanged; keyboard reference action bound to F1
- [X] T012 [US2] Register `backlog.r8_516.ac02_panel_focus_song_intact` in tests/qt/CMakeLists.txt

## Phase 5: User Story 3 - Every listed panel really opens (P2)

- [X] T013 [US3] tests/gui/test_palette_catalogue.cpp case `everyAvailablePanelEntryOpens`: both shells, every available Panel entry through the default route; failures named; panel widget visible
- [X] T014 [US3] Register `backlog.r8_516.ac04_every_panel_entry_opens` in tests/qt/CMakeLists.txt

## Phase 6: User Story 4 - F1 reference and editable shortcuts (P3)

- [X] T015 [US4] Register `backlog.r8_516.ac03_f1_reference_lists_live_map` (test_shortcut_help rowsMatchLiveMap) and `backlog.r8_516.ac03_shortcut_refusals` (test_keyboard_action_map assignClearResetAndRefusals) in tests/qt/CMakeLists.txt

## Phase 7: Polish

- [X] T016 Add rows for the new tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv when the core filter drops them; check the test-honesty list for the new PASS_REGULAR_EXPRESSION program
- [X] T017 Build mg_core_tests and mg_studio_tests through the token and run quickstart.md's regex plus `^governance\.(interface_index|r6_test_honesty)$`; plant the fault (history ignored) and see ac01 and ac01_core fail, then revert
- [X] T018 Delete RESUME.md; tick tasks

## Dependencies

T002-T003 before US1 and US2. US1 (T004-T008) and US2 (T009-T012) touch command_palette.cpp in sequence (US1 first). US3 and US4 only add tests and can run in parallel with US2. T016-T018 last.

## Parallel examples

- T004 alongside T006 (different files).
- T013 and T015 alongside T009-T011.

## Implementation strategy

MVP is US1 (the only ask MG-598 misses entirely). Then US2, US3, US4, polish.

## Phase 8: Convergence

- [X] T019 Make the 15 studio2 panel entries open (dock:dockMgl, dock:dockGenerators, dock:dockFindingAudition, dock:dockRoles and its tabs catalog, cards, progress, filters, coverage, queue, findings, handoffs, conflicts, results, stages: 4 docks not visible, 6 tabs without a panel widget, 5 routes refused) or list them as unavailable with a reason in the studio2 shell, then remove the "<= 15 studio2 failures" allowance in tests/gui/test_palette_catalogue.cpp everyAvailablePanelEntryOpens per FR-008, US3/AC1. Done: the Panels-tab-only docks open in the Panels tab; Roles session tabs that do not exist without a song workspace are listed as unavailable with a reason; the Review hub selects a Roles tab by its roleView; the test fails on any failure in either shell, focus in the panel included (studio2 74 entries open)
