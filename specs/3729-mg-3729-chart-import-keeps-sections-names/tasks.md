# Tasks: chart-import keeps sections, title and names; no trailing empty bar (MG-3729)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/chart-lane-name.md
**Tests**: requested (ledger AC-1..AC-4, research P9-P11), planted MIDI only.

## Phase 1: Setup

- [X] T001 Confirm the export writes each SECTION name as an FF06 marker at its start (src/mgl/chart_expand.cpp) and the LANE parser shape (src/mgl/chart_reader.cpp)

## Phase 2: Foundational (format)

- [X] T002 Add `std::string name` to LaneMidi in include/midigenesis/mgl/chart.h
- [X] T003 Parse the last LANE option `name="TEXT"` ("1-200 bytes, no `\"` or line break"; refusals: unterminated or empty quote, second name, text after the quote) in src/mgl/chart_reader.cpp
- [X] T004 Use LaneMidi::name as the lane's exported track name in src/mgl/chart_expand.cpp
- [X] T005 In MAP charts, let a last-section TAKE note end up to 4 x PPQ ticks after the section end in src/mgl/chart_expand.cpp

## Phase 3: User Story 1 - markers become sections (P1)

- [X] T006 [US1] Collect FF06 markers (tick, track, file order) instead of text_dropped; section starts from markers (snap, free bar line, merge), "Part 1" for leading bars, "Name k" splits, diagnostics marker_moved / no_markers and loss markers_dropped, in src/mgl/chart_import.cpp
- [X] T007 [US1] Planted tests: 3 markers -> 3 SECTIONs, no text_dropped; 10 markers -> 10 SECTIONs with the same names and start bars and the same markers after export; off-bar marker moved; marker across a sounding note moved or dropped; no markers -> no_markers, in tests/mgl/chart_import_check.cpp

## Phase 4: User Story 2 - title (P2)

- [X] T008 [US2] SONG from track 0's first non-empty name (quotes, line breaks removed, 200 bytes); ImportOptions::title empty by default, fallback "Imported MIDI" with no_title, in src/mgl/chart_import.cpp and include/midigenesis/mgl/chart_import.h
- [X] T009 [US2] Planted tests: title kept; no title -> no_title, in tests/mgl/chart_import_check.cpp

## Phase 5: User Story 3 - track names (P2)

- [X] T010 [US3] Write `name="..."` on a part's primary lane when its cleaned source name differs from the dialect name; name accounting per FR-010, in src/mgl/chart_import.cpp
- [X] T011 [US3] Planted tests: "Lead Vox" and "17 Trumpet" on the exported tracks; factory names write no name=; LANE name= reader refusals; a chart without name= builds as before, in tests/mgl/chart_import_check.cpp

## Phase 6: User Story 4 - no trailing empty bar (P3)

- [X] T012 [US4] Bar layout for onsets with the 4 x PPQ tail; no bar for a signature on the last bar line, in src/mgl/chart_import.cpp
- [X] T013 [US4] Planted tests: end of track after the last note, a note ringing 1 tick past the last bar line -> bars = last onset bar, no "no notes start in bar" remark, duration kept; signature on the last bar line, in tests/mgl/chart_import_check.cpp

## Phase 7: Polish

- [X] T014 Build mg_core_tests and midigenesis; run core.chart_import and cli.chart_import; update the importer header comment

## Phase 8: Amendment 2026-12-19 (b) - marker-exact sections (US1, FR-002/003/011/012/014, SC-006)

**Goal**: SECTION (name, start bar) equals the source markers; crossing notes stay in the earlier TAKE and are counted.
**Independent test**: the planted 10-marker file with a bass anticipation at every start imports with 10 SECTIONs at
the marker bars, `notes_cross_section` counted, and a note-exact round trip.

- [X] T015 [US1] In a chart with MAP lines skip the per-section TAKE end check and, after all sections are built, refuse any literal note ending more than 4 x PPQ ticks after the song end ("TAKE exceeds section"); charts without MAP lines keep the per-section check, in src/mgl/chart_expand.cpp
- [X] T016 [US1] Section starts at exactly the marker bars (off-grid: nearest bar line, earlier on a tie or when the later is the song end, `marker_moved` per marker); bars laid to cover every marker tick; markers on an already-taken bar counted as loss `chart.import.markers_merged` (first keeps bar and name; `markers_dropped` no longer emitted); diagnostic `chart.import.notes_cross_section` per note sounding across a section start; splits of over-long segments unchanged, in src/mgl/chart_import.cpp
- [X] T017 [US1] Planted tests: 10 markers with a bass anticipation across every section start -> SECTIONs equal markers, notes_cross_section = 9, no marker_moved/markers_merged, note-exact; off-grid marker moved and reported; two markers on one bar -> one section, one markers_merged; marker past the last note -> own bar; a MAP chart TAKE note past the song end + 4 x PPQ refused; update the old marker_moved/markers_dropped case, in tests/mgl/chart_import_check.cpp
- [X] T018 [P] List notes_cross_section and markers_merged beside the chart-import report codes if the codes are listed, in docs/cli/README.md
- [X] T019 Build mg_core_tests and midigenesis (build token, --target); run ctest -R "^(core|cli)\.chart" -j 8

## Dependencies

T002-T005 before US3 and US4; US1 and US2 independent; T014 last. T015 before T016 (crossing TAKE notes must build); T017 after T016; T019 last. All test tasks share one file (sequential).
MVP: US1 (sections), then US2-US4.
