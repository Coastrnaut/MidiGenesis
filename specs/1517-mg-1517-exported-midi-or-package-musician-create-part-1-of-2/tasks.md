# Tasks: The studio's production MIDI export equals `midi-export`, report included (MG-1517)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/report-lines.md
**Tests**: requested by the spec (FR-006): `backlog.cap_0172.ac01_studio_export_production_midi`.

## Phase 1: Setup

- [X] T001 Confirm the slot builds the touched targets (mg_core, midigenesis, midigenesis_studio, mg_core_tests) with the agent-ninja-release preset

## Phase 2: Foundational

- [X] T002 Add `std::vector<std::string> midiExportReportText(const std::string& target, const midi::SmfExportReport& r)` (head line `export_report: <target> items=<n>` then `midiExportReportLines(r)`; empty for an empty report) to include/midigenesis/export/package.h and src/export/package.cpp, and make `printMidiExportReport` print exactly those lines

## Phase 3: User Story 1 - Production MIDI from the studio is the same as from the command line (P1)

**Goal**: same files and same report lines from the guided export and `midi-export`.
**Independent test**: `backlog.cap_0172.ac01_studio_export_production_midi`.

- [X] T003 [US1] Add `songFile` and `midiReport` to `AssistantResult` in include/midigenesis/export/export_assistant.h and fill them from the production export result in src/export/export_assistant.cpp (empty when no production item ran)
- [X] T004 [US1] Show `midiExportReportText(songFile, midiReport)` after the "Exported ..." sentence in the dialog status text in src/gui/export_assistant_dialog.cpp (nothing when empty; failure and cancel paths unchanged)
- [X] T005 [P] [US1] Add mode `studio_production SONG PARENT NAME` to tests/core_standalone/export_guard_check.cpp: load the project, run `runAssistantExport` with song file, track files and stem metadata, write the report lines to stdout between `REPORT-BEGIN`/`REPORT-END`, print `export_guard_check studio_production: OK`
- [X] T006 [US1] Write tests/cli/export_studio_production.cmake: build a project with two overlapping notes of one key, a tempo change and a key change (tests/cmake/production_song.cmake), run the mode and `midigenesis midi-export --dir --name`, compare ps_tree of both folders, require no `full_composition.mid`/`composition.json`/`score.musicxml`/`export_report.json`, require the conductor track first (ps_events with mg_oracle_smf), compare the report lines (CLI stderr) and require at least one
- [X] T007 [US1] Register `backlog.cap_0172.ac01_studio_export_production_midi` in tests/cli/CMakeLists.txt (TIMEOUT 300)

## Phase 4: Polish

- [X] T008 Build and run the feature test plus the touched areas' tests (export assistant, export_guard_check modes, midi-export CLI tests)

## Dependencies

T002 → T003 → T004; T005 needs T003; T006 needs T005; T007 needs T006; T008 last. MVP = US1 (the only story).

## Run notes (2026-12-19)

- Built targets only (owner rule of 2026-12-18): mg_core_tests, midigenesis, mg_oracle_smf, mg_qt_tests (mg_gui compiled with it). Ran this group's own tests (backlog.cap_0172.ac01, cap_0172.ac05, cap_0173.ac03, cap_0497.ac01/ac02/ac03) and the cli.* suite (src/cli changed): all pass after the fixes listed in git history; the wider touched-area runs named above were replaced by that rule and are left to the gate.
