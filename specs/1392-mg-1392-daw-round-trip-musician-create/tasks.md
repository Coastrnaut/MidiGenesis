# Tasks: From MidiGenesis to a DAW and back as a new version

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this
build phase.

## Phase 1: Setup

- [X] T001 Make the fixture song `tests/daw/fixtures/fresh_export/song.mid` (two tracks, one metre change, one tempo change, one marker, notes written by hand) with its description in `tests/daw/fixtures/fresh_export/README.md`

## Phase 2: Foundational

- [X] T002 Add the import flag to `Actor` in `include/midigenesis/workspace/service.h`, its label in `src/workspace/service.cpp`, and accept the author `import` as the person in the version details and in `src/orchestration/provenance_badges.cpp`

## Phase 3: User Story 1 - Bring a DAW edit back as a new version (P1)

**Goal**: an import continues the song's history. **Independent test**: `ws.import.daw_reimport_provenance`.

- [X] T003 [US1] Write `tests/core_standalone/workspace_midi_reimport_check.cpp`: new version with author `import`, file name and SHA-256, parent and earlier version unchanged and reachable, undo, unchanged file, every kind of lock, unreadable file, title and constraints kept, plan detached; register it in `tests/workspace_import.cmake`
- [X] T004 [US1] Implement `reimportMidi` in `include/midigenesis/workspace/midi_reimport.h` and `src/workspace/midi_reimport.cpp` (FR-001..FR-006, FR-011)
- [X] T005 [US1] Add the subcommand `reimport` with its option table, usage text, text and JSON output to `src/cli_ws/ws_cli.cpp`

## Phase 4: User Story 2 - Check a whole export folder in REAPER (P2)

**Goal**: one command prepares the check. **Independent test**: `daw.reaper_schema2_exact`.

- [X] T006 [US2] Add `EXPORT_DIR` and `PREPARE_ONLY` to `cmake/owner/reaper_import.cmake` as in contracts/reimport.md (FR-008, FR-009, FR-011)
- [X] T007 [US2] Write the hand-written reports for the song file and each stem in `tests/daw/fixtures/fresh_export/reports/` and say in each that no host ran
- [X] T008 [US2] Extend `tests/daw/ReaperSchema2Exact.cmake` and `tests/daw/CMakeLists.txt`: export the fixture song, prepare it, compare with the reports, then plant merged tracks, a wrong name and a wrong metre, a changed export file, and check that the manifest holds no absolute path (FR-010)

## Phase 5: Polish

- [X] T009 [P] Describe `reimport` in `docs/cli/README.md` and the export folder check in `docs/lab/reference/guides/daw-compatibility.md`, with what was not tested in a DAW
- [X] T010 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [X] T011 Compile `midigenesis`, `midigenesis_ws`, `mg_core_tests` and `mg_repo_check` without warnings
- [x] T012 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5686, 4695, 5685, 1660 Passed) Run `ws.import.daw_reimport_provenance`, `daw.reaper_schema2_exact`, `core.workspace_legacy_import_standalone` and `workspace.ws_cli_process` (left to the final test run)
- [ ] T013 Owner step: import an export folder with REAPER and compare its reports with `mg_repo_check daw-reaper-reports` (open part of AC-1)

## Dependencies

T002 before T004; T003 before T004; T004 before T005; T001 before T007; T006 and T007 before T008; T011 after all code; T012 and T013
last.

## Parallel example

User Story 1 (workspace) and User Story 2 (owner script and fixtures) share no file.

## Implementation strategy

User Story 1 first; User Story 2 is independent.

## Phase 6: Convergence

- [X] T014 Write file names relative to the run folder into `jobs.tsv` and give REAPER its absolute list only for the run in `cmake/owner/reaper_import.cmake`, and check it in `tests/daw/ReaperSchema2Exact.cmake` per US2/AC1 (contradicts)
