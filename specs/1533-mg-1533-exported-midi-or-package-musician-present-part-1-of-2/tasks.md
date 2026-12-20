# Tasks: MG-1533 controller ramps, export marks round trip, honest export report

**Input**: spec.md, plan.md, data-model.md, contracts/report-and-ramp.md
**Tests**: requested by the ledger acceptance (one named test per AC).

## Phase 1: Setup

- [X] T001 Add the MG-1533 modes (ramp, marks, tempo, reader, rows, accent) to tests/export/export_owner_check.cpp, the independent reader tests/export/independent_reader.cpp, and the registrations in tests/export/export_owner.cmake

## Phase 2: User Story 1 - controller ramps (P1, AC-1)

- [X] T002 [US1] Add rampLine to include/midigenesis/pianoroll/expression.h and src/pianoroll/expression.cpp ("every point kept"; sustain keeps drawLine's on/off rule)
- [X] T003 [US1] Shift-drag in ExpressionLaneWidget draws with rampLine (src/gui/expression_lane.cpp)
- [X] T004 [US1] Test `backlog.cap_0178.ac01_controller_ramp_monotonic` (mode ramp): spacing, monotonic up and down, one edit, song JSON save and reopen equal

## Phase 3: User Story 2 - marks round trip (P1, AC-2)

- [X] T005 [US2] Read `<rights>` into metadata licence in src/export/musicxml_import.cpp
- [X] T006 [US2] Test `backlog.cap_0178.ac02_ai_marks_round_trip.both_formats` (mode marks; the existing `backlog.cap_0178.ac02_ai_marks_round_trip` covers the MIDI AI mark): bundle with mark and licence; both files read back both values

## Phase 4: User Story 3 - classes, reader, accent (P1, AC-3, AC-4, AC-7)

- [X] T007 [US3] Add dropAudibility and exportDropClassLines to include/midigenesis/export/package.h and src/export/package.cpp; print `export_drop_class:` lines in exportOne (src/cli/main.cpp)
- [X] T008 [US3] Add top_voice_accent drops to toMusicXml in src/export/package.cpp (chord = 2+ notes, one non-drum track, same start; top >= 10 above the loudest other; not when the chord is written with accent/marcato, the mark of its first note)
- [X] T009 [US3] Test `backlog.cap_0178.ac03_tempo_drop_classed_audible` (mode tempo)
- [X] T010 [US3] Test `backlog.cap_0178.ac04_losses_confirmed_by_independent_reader` (mode reader) with tests/export/independent_reader.cpp reading full_composition.mid and score.musicxml
- [X] T011 [US3] Test `backlog.cap_0178.ac07_lost_top_voice_accent_listed` (mode accent)

## Phase 5: User Story 4 - studio report view (P2, AC-5)

- [X] T012 [US4] Add exportReportRows to package.h/.cpp; MainWindow::exportBundleTo keeps the rows (exportReportView()) and puts them in the status tool tip and accessible description (src/gui/mainwindow.cpp/.h)
- [X] T013 [US4] Test `backlog.cap_0178.ac05_report_view_matches_json` (mode rows): rows equal export_report.json items read from disk, in order

## Phase 6: User Story 5 - register check (P2, AC-6)

- [X] T014 [US5] Add RegisterCheck/registerCheck to package.h/.cpp; print `register_check:` in exportOne; show it in MainWindow::exportBundleTo and the guided export status (src/gui/export_assistant_dialog.cpp)
- [X] T015 [US5] Test `backlog.cap_0178.ac06_register_check_reported_on_export` (tests/export/export_owner_register.cmake: core lines plus `midigenesis export` on a song inside and one outside its ranges)

## Phase 7: Polish

- [X] T016 Build the touched targets; run `^backlog\.cap_0178\.`, the export report goldens (`r6_export|export_report|export\.`) and the CLI/studio export tests; record any golden change in the plan's version note

## Dependencies

T001 first; US1, US2, US5 independent; US3 before US4 (rows show the class). Edits to src/export/package.cpp and src/cli/main.cpp run in order.

## Phase 8: Convergence

- [X] T017 Confirm the score's overlap_truncated item with the independent reader (the truncated note's written duration in score.musicxml) instead of letting it pass unchecked, in tests/export/independent_reader.cpp and tests/export/export_owner_check.cpp per FR-006/SC-003 (partial)
- [X] T018 Run the existing export report goldens (core.r6_export_drop_report, cli.r6_export_report, cli.r6_export_report_every_path, unit.r6_mcp_export_report, backlog.cap_0177.ac05/ac06) per SC-006 (partial)
- [X] T019 Add the SC-001 case (8 value steps over 16 grid steps: 17 events) to mode ramp in tests/export/export_owner_check.cpp per SC-001 (partial)
- [X] T020 Assert the register line in the guided export status in tests/gui/test_export_assistant.cpp per FR-008 (partial)
