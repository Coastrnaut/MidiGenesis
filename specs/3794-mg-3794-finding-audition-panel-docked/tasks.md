# Tasks: Finding audition panel docked in the studio (MG-3794)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/docked-panel.md

## Phase 1: Foundational

- [ ] T001 Keep the import report per song of the session: `loadSong(c, label, report)` and `importReport()` in src/gui/document.h and src/gui/document.cpp; src/gui/mainwindow.cpp importMidiFile passes its report (FR-002)
- [ ] T002 Add `setBeforeLoad` to src/gui/ab_audition_controller.h/.cpp, run at the start of `load` (FR-007)
- [ ] T003 Add `listenOnly(idPrefix, label, nameA, nameB)` to src/gui/ab_audition_panel.h/.cpp: own key ids, no accept button or key, side names in the buttons (FR-008)

## Phase 2: User Story 2 - the panel follows the song (P1)

- [ ] T004 [US2] Add `followDocument` to src/gui/finding_audition_panel.h/.cpp: pending mark, immediate invalidation when the song differs, refresh by timer, on show and before an audition, choice kept by code, track, note ids, start and end tick (FR-003 to FR-006)

## Phase 3: User Story 1 - open it from the studio window (P1)

- [ ] T005 [US1] Dock it as dockFindingAudition with actionShowFindingAudition (Ctrl+Alt+F) and the two before-load hooks in src/gui/studio_shell.h/.cpp; panel tables in src/shell/layout.cpp, src/shell/levels.cpp, src/shell/palette.cpp and src/gui/panel_help.cpp (FR-001, FR-007, FR-009)
- [ ] T006 [US1] Catalogue and references: resources/ux/ia-catalogue.json, resources/MANIFEST.json, tests/governance/r8/resources_digests.cmake, tools/repo_check/data/ux/keyboard.md and capability-map.md, tests/fixtures/r8/mg1074/professional_surface_before.txt, generated panel reference and IA view (FR-009)

## Phase 4: Tests

- [ ] T007 [US1] Slot `docked` in tests/gui/test_finding_audition.cpp: a real MIDI file with an unended note imported in a studio2 window; menu and key show, raise and focus the panel; the finding is listed and auditioned; the Compare controller and the panel never both hold a pair; the song is unchanged (SC-001, SC-003, SC-004)
- [ ] T008 [US2] Slot `refreshesOnRevision` in the same file: edit, undo, another song, hidden panel, removed and kept choice, equal-song change notice (SC-002)
- [ ] T009 Register gui.critique.finding_audition_docked and gui.critique.finding_audition_refreshes_on_revision in tests/qt/CMakeLists.txt

## Phase 5: Polish

- [ ] T010 Build mg_core_tests, mg_studio_tests and mg_repo_check; run quickstart.md and the governance checks (interface index, test honesty, resources digests, dropped list)

## Dependencies

T001-T003 -> T004 -> T005 -> T006; T007-T009 after T005; T010 last. MVP: T001-T005, T007.
