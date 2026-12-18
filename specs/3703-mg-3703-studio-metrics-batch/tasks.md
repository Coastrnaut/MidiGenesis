# Tasks: All-metrics batch table (`studio metrics batch`, MG-3703)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: requested by the spec (SC-001..SC-005): one Qt-free check program and one CLI test.

## Phase 1: Setup

- [X] T001 Create tests/cli/studio/metrics_batch/ and the evidence/ folder of the feature

## Phase 2: Foundational

- [X] T002 Move the song loader of `cmdAnalyze` into core as `analysis::openSongForAnalysis(path, notes)` in include/midigenesis/analysis/metrics_batch.h and src/analysis/metrics_batch.cpp; `loadAny` in src/cli/main.cpp calls it with std::cerr (same behaviour)
- [X] T003 Add `CommandRow::valueOptions` in src/cli/studio/studio_core.h and honour it in `parse()` in src/cli/studio/studio_core.cpp (a listed option takes a value for that row even when it is a global flag)

## Phase 3: User Story 1 - one table for a list (P1)

- [X] T004 [US1] Core: `parseBatchList(text, listFolder)` (comments, blank lines, first tab field, trailing CR removed, relative to the list folder, duplicate text refused, empty refused) in src/analysis/metrics_batch.cpp
- [X] T005 [US1] Core: `scoreBatchEntry(entry, leadTrack)` = analyze --all values (registryReport; number text via Json(value).dump()) and `batchTableText(rows, scorerSha)` with the FR-003 header and cell sanitising, in src/analysis/metrics_batch.cpp
- [X] T006 [US1] Core: `metricsBatchScorerSha256()` per research R3 in src/analysis/metrics_batch.cpp
- [X] T007 [US1] Studio: src/cli/studio/studio_metrics_batch.cpp row `metrics batch` (songOptional, valueOptions {list, lead-lane-from, jobs}, catalog params/output/examples, exit codes 0,2,3,5,7), temp-file write and rename, summary JSON; register in src/cli/studio/studio_commands.cpp and declare in src/cli/studio/studio_core.h; map params in src/cli/studio/studio_core.cpp
- [X] T008 [US1] Check program tests/cli/studio/metrics_batch/metrics_batch_check.cpp: compares a table with analyze --all JSON files cell by cell (value text and unknown explanation)
- [X] T009 [US1] CLI test tests/cli/studio/metrics_batch/metrics_batch_cli.cmake + registration in tests/cli/CMakeLists.txt: fixtures, rerun byte-identical, refusals (empty list, duplicate, missing --all, exists, bad --jobs)

## Phase 4: User Story 2 - every empty cell explained (P1)

- [X] T010 [US2] Failed rows (`error: io|parse|melody-track: ...`, empty sha256 when unreadable, `not scored`) in src/analysis/metrics_batch.cpp; CLI test adds an unreadable and a non-MIDI garbage entry

## Phase 5: User Story 3 - lead lane per file (P2)

- [X] T011 [US3] `parseLeadMap` (entry not in list, mapped twice, no track refused) and the melody-track replacement rule in src/analysis/metrics_batch.cpp; CLI test compares a mapped row with `analyze --all --melody-track NAME`

## Phase 6: User Story 4 - speed (P2)

- [X] T012 [US4] `--jobs N` threads (atomic index, preallocated rows) in src/cli/studio/studio_metrics_batch.cpp or core; CLI test compares --jobs 1 and 4
- [X] T013 [US4] Time 100 files (batch --jobs 1, --jobs 4, analyze loop) and write specs/3703-mg-3703-studio-metrics-batch/evidence/timing.md

## Phase 7: Polish

- [X] T014 Regenerate the generated catalogue, CLI reference, parity map, action audit and interface index (cmake/regen_generated.cmake)
- [X] T015 Document the command in docs/cli/README.md (one entry)
- [X] T016 Targeted tests (feature tests, cli studio suite, metric/analyze tests) and `ctest --preset agent-ninja-product`

## Dependencies

T002, T003 before US1; US2-US4 extend the US1 files (sequential, same files). T013 after T012. T014-T016 last.

## Parallel opportunities

T008 can be written beside T004-T007 (different file). Otherwise the work shares src/analysis/metrics_batch.cpp.

## Implementation strategy

MVP = US1 + US2 (one table with explained cells); US3 and US4 follow in the same branch before the hand-back.

## Phase 8: Convergence

- [X] T017 Add a lead-map row naming a missing track to tests/cli/studio/metrics_batch/metrics_batch_cli.cmake and expect `error: melody-track` with every cell `not scored` per US3/AC2 (partial)
- [X] T018 Review the scorer digest's metric version field in src/analysis/metrics_batch.cpp and name it in spec FR-007 per FR-007 (unrequested)
- [X] T019 Review the summary's `jobs` field in src/cli/studio/studio_metrics_batch.cpp and name it in spec FR-012 and contracts/cli.md per FR-012 (unrequested)

## Phase 9: Clarification 2026-12-18 (lead track by index)

- [X] T020 [US3] `leadTrackIndex` and `melodyTrackByIndex` in src/analysis/metrics_batch.cpp; a `#N` map value selects the track at index N per FR-008 and Clarifications
- [X] T021 [US3] `metrics_batch_check index` (every pitched track: `#N` row equals the by-name row; out-of-range and unpitched refused) and a `#N` CLI row equal to analyze --all --melody-track in tests/cli/studio/metrics_batch/
