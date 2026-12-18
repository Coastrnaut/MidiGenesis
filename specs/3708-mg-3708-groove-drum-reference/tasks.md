# Tasks: Drum-part mode for `studio metrics batch` and the Groove funk drum reference (MG-3708)

**Input**: specs/3708-mg-3708-groove-drum-reference/ (spec.md, plan.md, research.md, data-model.md, contracts/)
**Tests**: required by the spec (SC-001..SC-006); synthetic MIDI only.

## Phase 1: Setup

- [X] T001 Commit the Roland-to-GM map (page GM Mapping column: 22 and 26 drop, the other 20 page pitches map to themselves) in resources/analysis/statistics/groove-roland-to-gm.tsv and record its sha256 in research.md R4

## Phase 2: Foundational (core extract)

- [X] T002 Declare DrumMap, parseDrumMap ("two tab-separated fields; FROM unique; numbers decimal without sign"), drumPart, applyDrumMap and barWindows in include/midigenesis/analysis/metrics_batch.h
- [X] T003 Implement them in src/analysis/metrics_batch.cpp (drum part = channel 9 or role Drums/Percussion; window k = bars [kN,(k+1)N), length = bar of last onset + 1, trailing partial skipped and counted; tempo/meter/sections/controls shifted; durations clipped)

## Phase 3: User Story 1 - drum part and windows in the batch (P1) MVP

**Independent test**: part-mode rows equal `analyze --all` on the saved extract, byte-identical reruns and jobs.

- [X] T004 [US1] Add part-mode scoring (rows per window, notes and dropped_notes, failed rows `error: drum-part|window: ...`) and the part-mode table writer in src/analysis/metrics_batch.cpp
- [X] T005 [US1] Add `--part`, `--drum-map`, `--window-bars` (validation order, usage refusals, studio.validation.drum_map, studio.io.drum_map, summary fields part, drum_map_sha256, window_bars, windows, partial_windows_skipped) and catalogue text in src/cli/studio/studio_metrics_batch.cpp
- [X] T006 [US1] Add checker modes `extract` (save the drum part / window extract as .mgproj) and `part-units` (map parsing, window cutting, empty part) in tests/cli/studio/metrics_batch/metrics_batch_check.cpp
- [X] T007 [US1] Add cases B6 (drum-part rows equal analyze on extracts), B7 (windows and partial count), B8 (map: drop and move, sha256 in summary), B9 (refusals, rerun and --jobs byte identity, MG-3703 table unchanged) in tests/cli/studio/metrics_batch/metrics_batch_cli.cmake, with a synthetic drums-plus-bass fixture written by the checker

## Phase 4: User Story 2 - Groove reference statistics (P2)

**Independent test**: synthetic info.csv and synthetic tables give planted counts, quantiles and shares; rerun identical.

- [X] T008 [US2] Implement `mg_evidence groove-reference list` (info.csv parsing, style filter funk/soul/hiphop/rock, eval_session exclusion, counts per drummer with fill_beat_ratio) in tools/evidence/groove_reference.cpp
- [X] T009 [US2] Implement `mg_evidence groove-reference stats` (table parsing, join, 9 metrics, quantile7, clusterBootstrapCi 2000/3708/0.95, drummer medians, thin, funk 200 below/above/outside shares, input hashes, attribution, canonical JSON with 6-decimal rounding, refuse existing out) in tools/evidence/groove_reference.cpp
- [X] T010 [US2] Register the command in tools/evidence/commands.h, tools/evidence/commands.cpp and tools/evidence/CMakeLists.txt
- [X] T011 [US2] Add the synthetic test (info.csv, MIDI written by the test, planted tables; counts, quantiles, shares, no-path scan, byte-identical rerun) in tests/evidence/groove_reference/ and register evidence.groove_reference in tests/evidence/CMakeLists.txt

## Phase 5: User Story 3 - descriptive human-performance statistics (P3)

- [X] T012 [US3] Add include/midigenesis/analysis/drum_descriptives.h and src/analysis/drum_descriptives.cpp (ghost share, velocity gap, hat IQR, per-16th microtiming in ms on 4/4 bars, non_4_4_onsets) and list the source in the core CMake source list
- [X] T013 [US3] Unit cases (ghost 0.25 and gap 70; no-ghost gap null; +10 ms kick at position 0) as checker mode `descriptives` in tests/cli/studio/metrics_batch/metrics_batch_check.cpp, registered under core.metrics_batch_units
- [X] T014 [US3] Pool the descriptive statistics in the stats step (reopen listed files, same map and windows) in tools/evidence/groove_reference.cpp, covered by T011's test

## Phase 6: Polish and real run

- [X] T015 Regenerate the catalogue, CLI reference, parity report, action audit, studio.py client and interface index (cmake/regen_generated.cmake) and add the honesty reasons for new pass-regex tests
- [ ] T016 Build, run the targeted tests (metrics_batch, groove_reference, studio catalogue and generated checks) and agent-ninja-product
- [ ] T017 Real offline run in MidiGenesis-tmp/groove-run (list, both batches, stats), rerun byte-identity, scan the statistics file for paths and file names, commit resources/analysis/statistics/groove-drum-reference-v1.json and record counts and timings in specs/3708-mg-3708-groove-drum-reference/evidence/run.md

## Dependencies

T001 -> T003 -> T004 -> T005 -> T006/T007; T012 -> T013, T014; T008 -> T009 -> T010 -> T011; T015..T017 last.
US2 needs US1's tables for the real run only; its synthetic test uses planted tables.

## Parallel opportunities

T008/T009 (tools/evidence) and T012 (src/analysis/drum_descriptives) touch disjoint files from T004-T007.

## Implementation strategy

MVP = US1 (the batch part mode): report its sha to the lead as soon as its tests pass, then US2/US3 and the real run.

## Phase 7: Convergence

- [ ] T018 Give the fill/beat file ratio per drummer inside the descriptive block (descriptive.fill_beat_ratio) in tools/evidence/groove_reference.cpp, checked in tests/evidence/groove_reference/test_groove_reference.cpp, per FR-015 (partial)
- [X] T019 Apply research's rulings (membership count per style, citation wording, two limits, no pass/fail, rough interval label, visibility) in tools/evidence/groove_reference.cpp, the test, research.md R8, spec FR-016a and evidence/run.md, then rebuild, rerun evidence.groove_reference and regenerate resources/analysis/statistics/groove-drum-reference-v1.json, per FR-016a (partial)
- [X] T020 Apply research's acceptance fixes (per-drummer reference counts beside every share, leave-one-drummer-out sensitivity with the "mostly one drummer" label and citation note, the 10% unknown screen as "not applicable") in tools/evidence/groove_reference.cpp with planted tests in tests/evidence/groove_reference/test_groove_reference.cpp, then rebuild, test and regenerate the statistics file on the lead's go, per FR-016b (partial)
- [X] T021 Make the part-mode summary's map and window fields absent rather than null (the catalogue schema subset allows one type per field; core.r6_studio_catalog_schema failed on ["string","null"]) in src/cli/studio/studio_metrics_batch.cpp, then rerun core.r6_studio_catalog_schema and regenerate the catalogue on the lead's go, per FR-007 (contradicts)
