# Tasks: Package export fidelity report (MG-648, R6-027)

**Input**: Design documents from `specs/648-mg-648-package-export-fidelity-report/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/export_report.schema.md, quickstart.md

**Tests**: required (test-first). Named tests: `core.r6_export_drop_report`, `cli.r6_export_report`. Existing suites
(`unit.`, `cli.export`, `oracle.`) stay green and are named as prefixes only.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create the planted fixture `tests/fixtures/r6_export/planted.mgproj` (ppq 480, 4/4, 2 bars; tempo 120 BPM at tick 0, 121.5 BPM at tick 1920, 100 BPM at tick 9600 after the last measure; key C major, key change to D dorian at bar 1 and to G major at bar 10; one piano track with a C-E-G onset group of lengths 960/480/480 at tick 0, pitch 62 twice at tick 960, pitch 65 at tick 1920 for 960 ticks and at tick 2400 for 480 ticks) with a valid `contentSha256` header

## Phase 2: Foundational (blocking)

- [X] T002 Declare `ExportDrop`, `ExportDropReport` (fields per data-model.md: disposition "`dropped`, `changed` or `fixed` (`fixed` only for `same_pitch_overlap`)", track/tick/pitch "null" when none), `MusicXmlReport::drops`, `BundleResult::dropReport` and `makeExportDropReport` in `include/midigenesis/export/package.h`; declare `SmfKeyApprox` and `SmfExportReport::keyApprox` in `include/midigenesis/midi/smf.h` (stub bodies so tests compile)

## Phase 3: User Story 1 - Every export difference is listed item by item (P1) MVP

**Goal**: one sidecar `export_report.json` per package listing every difference as an item.
**Independent test**: `core.r6_export_drop_report`, `cli.r6_export_report` (golden part).

### Tests first (must fail before T006-T009)

- [X] T003 [P] [US1] Write `tests/core_standalone/r6_export_drop_report_check.cpp`: planted song in code; asserts one item per planted case with target/kind/disposition/track/tick/pitch (US1 AS1-AS5), MIDI read-back has no same-pitch overlap and keeps the note count (AS5, SC-004), clean song has no `tempo_change`/`key_change`/`chord_duration`/`duplicate_pitch`/`same_pitch_overlap` item (AS6), the missing-item detector names a removed planted item (AS7), sidecar equals `toJson()`, counts equal items, manifest lists the sidecar sha256 (FR-001, FR-005), repeat export byte-identical (FR-007), structure check recorded `checked=true` with 0 issues and `checked=false` without a score (US2 AS2-AS3), a drum-only song gives a report with one `percussion_track` item per drum track (Edge Cases)
- [X] T004 [US1] Register `core.r6_export_drop_report` in `tests/CMakeLists.txt` (mg_test_program in mg_core_tests, links mg_core, PASS_REGULAR_EXPRESSION `r6_export_drop_report_check: OK`); configure, build and see it fail
- [X] T005 [P] [US1] Write `tests/scripts/r6_export_report_check.py` and register `cli.r6_export_report` in `tests/CMakeLists.txt` (`python -I`, passes the `midigenesis` path, fixture, golden and an output dir): exports the planted fixture twice `--no-audio`, compares the sidecar with `tests/fixtures/r6_export/planted.export_report.json` (missing and extra items named), checks repeat identity, the manifest hash, `musicxmlStructure`, and a self-check that removing any one golden item fails the comparison; see it fail

### Implementation

- [X] T006 [US1] Fill `SmfExportReport::keyApprox` in `compositionToSmf` for keys whose mode is not major/ionian/minor/aeolian in `src/midi/smf.cpp` (rewrites and `describe()` unchanged)
- [X] T007 [US1] Record one `ExportDrop` next to every `unsupported` insert in `toMusicXml` (tempo rounded/after end, key after end, percussion, microtiming, controllers, velocities, chord_duration per note, overlap_truncated per group, duplicate_pitch per merged note, legato per group) in `src/export/package.cpp`
- [X] T008 [US1] Implement `makeExportDropReport`, `ExportDropReport::counts()` and `toJson()` (schema `midigenesis.export_report`, version 1, sorted items, null for -1) in `src/export/package.cpp`
- [X] T009 [US1] In `exportBundle` pass a report to `full_composition.mid` and each `variations/*.mid` write, build the report, write `export_report.json` before the manifest, return it in `BundleResult::dropReport` in `src/export/package.cpp`
- [X] T010 [US1] Generate the golden `tests/fixtures/r6_export/planted.export_report.json` from the reviewed export of the planted fixture and review every item by hand against T001's planted cases

## Phase 4: User Story 2 - CLI and studio show the report (P2)

**Goal**: the report reaches the person or agent.
**Independent test**: `cli.r6_export_report` (output-line part).

- [X] T011 [US2] Extend `tests/scripts/r6_export_report_check.py` to check the `export_report: <path> items=<n>` line and one `export_drop: <kind>=<count>` line per kind equal to the sidecar; see it fail
- [X] T012 [US2] Print the `export_report:` and `export_drop:` lines in `exportOne` in `src/cli/main.cpp` (existing lines and exit codes unchanged)
- [X] T013 [P] [US2] Add the "%n export difference(s) listed in export_report.json" status-line text in `MainWindow::exportBundleTo` in `src/gui/mainwindow.cpp`

## Phase 5: Polish and evidence

- [ ] T014 Re-run `cmake --preset windows-msvc`; Release build (`-j 8`, below-normal)
- [ ] T015 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_export_drop_report|cli\.r6_export_report)"` gives Total Tests: 2
- [ ] T016 Run the named tests in windows-msvc-release; core-release build and tests skipped (B6, gate covers)
- [ ] T017 Merge main (committed at once), Release build, full Release ctest (`-j 8`, below-normal); rerun load-related timeouts alone
- [ ] T018 Write evidence under `.autonomy/evidence/MG-648/<UTC>/` (commands, exit codes, log sha256, revision, golden copy)
- [ ] T019 Checklist count 0 (`grep -c "\- \[ \]" specs/648-mg-648-package-export-fidelity-report/checklists/*.md`); final P9 report

## Dependencies

- T001 -> T005, T010. T002 -> T003, T005 -> T004 -> T006..T009 -> T010 -> T011 -> T012 -> T014..T019. T013 after T002.
- US2 depends on US1 (the report must exist before it is shown).

## Parallel opportunities

- T003 and T005 (different files); T013 alongside T012 (different files).

## Implementation strategy

MVP = Phase 3 (sidecar with all items, golden). Then Phase 4 (CLI lines, status line), then evidence.
