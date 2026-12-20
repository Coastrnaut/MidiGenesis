# Tasks: MG-1530 cadential section endings, export plan proof, track loss preview, loss summary

**Input**: spec.md, plan.md, data-model.md, contracts/boundary-and-loss.md
**Tests**: requested by the ledger acceptance (one named test per AC).

## Phase 1: Setup

- [X] T001 Create the test program tests/export/export_owner_check.cpp (modes melody, plan, preview, summary) and register it with mg_test_program in tests/export/export_owner.cmake, included from tests/CMakeLists.txt

## Phase 2: User Story 1 - boundary-aware melody endings (P1, AC-1)

- [X] T002 [US1] Add `bool boundaryMelody = false` to gen::ComposeRequest in include/midigenesis/generators/song.h (default false: the exact existing route)
- [X] T003 [US1] Implement the ending pass in src/generators/song.cpp after the lyric step and before assignChannels, per contracts/boundary-and-loss.md (nearest chord tone, lower on tie; hold to section end; drop and retry while not longer than the median; report notes; metadata melody_endings=boundary)
- [X] T004 [US1] Write and read `"boundaryMelody": true` (only when on) in requestJsonImpl/requestFromImpl in src/export/package.cpp
- [X] T005 [US1] Add `--boundary-melody` to `midigenesis generate` in src/cli/main.cpp
- [X] T006 [US1] Test `backlog.cap_0175.ac01_boundary_aware_melody_endings` (mode melody): rule holds on every section with the mode on; fails on at least one section with it off; request round trip keeps the flag; metadata recorded; reproduce() identical

## Phase 3: User Story 2 - export plan before write (P1, AC-2)

- [X] T007 [US2] Test `backlog.cap_0175.ac02_export_plan_before_write` (mode plan) in tests/export/export_owner_check.cpp: planAssistantExport into a new chosen folder creates nothing; runAssistantExport with the shown plan writes exactly the planned files

## Phase 4: User Story 3 - track loss preview (P2, AC-3)

- [X] T008 [US3] Add TrackLossPreview, LossPreviewOptions, trackLossPreview and trackLossPreviewLines to include/midigenesis/export/export_assistant.h and src/export/export_assistant.cpp (two separate lists per track)
- [X] T009 [US3] Show the preview in the guided export dialog as list `exportLossPreview` (accessible name "Export loss preview"), refreshed with the plan, in src/gui/export_assistant_dialog.cpp/.h
- [X] T010 [US3] Test `backlog.cap_0175.ac03_track_loss_preview_two_lists` (mode preview): planted defaults and controllers land in the right list only, for the guided choices and with a score

## Phase 5: User Story 4 - loss summary (P2, AC-4)

- [X] T011 [US4] Add LossSummary and summarizeLosses(const ExportDropReport&) to include/midigenesis/export/package.h and src/export/package.cpp
- [X] T012 [US4] Print `export_summary: midi_losses=<a> musicxml_losses=<b> key_name_changes=<c>` in exportOne (src/cli/main.cpp) and name the three counts in MainWindow::exportBundleTo (src/gui/mainwindow.cpp)
- [X] T013 [US4] Test `backlog.cap_0175.ac04_loss_summary_by_target` (mode summary): exportBundle of a planted song with a MIDI rewrite, score losses and a modal key; three counts match the items and add up to the total; the CLI line is checked from tests/export/export_owner.cmake

## Phase 6: Polish

- [X] T014 Build the touched targets, run `^backlog\.cap_0175\.` and the export/CLI tests of touched areas; existing goldens unchanged

## Dependencies

T001 before the test tasks; US1..US4 are independent (different files except tests/export/export_owner_check.cpp and src/cli/main.cpp, edited in order).

## Phase 7: Convergence

- [ ] T015 Run the existing generation, export and reproduce goldens (cli.generate, cli.export, cli.reproduce, cli.r6_parity_golden, cli.mgl_corpus_*, the export report goldens) to show bytes unchanged with the mode off per FR-001/SC-005 (partial)
- [ ] T016 Assert the guided export's `exportLossPreview` list (accessible name "Export loss preview", one row per preview line, refreshed with the plan) in tests/gui/test_export_assistant.cpp per FR-006 (partial)
