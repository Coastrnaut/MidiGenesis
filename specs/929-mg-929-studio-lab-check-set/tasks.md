# Tasks: `studio lab check-set` and `studio validity levels --summary rho` (MG-929)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/check-set-cli.md](contracts/check-set-cli.md)
**Tests**: requested by the spec (SC-004 regex); goldens come from the Python reference.

## Phase 1: Setup

- [x] T001 Merge main into the group branch at the start of implement (resolve in one go, commit at once)
- [x] T002 Write the golden generator (scratchpad, `python -I`) that runs E43's stratum_songs/song_rows/metric_rows/level_manifest/freeze_check with a fake context over synthetic recorded results, E06/E60 make_cases() and the stats/random unit cases; commit its outputs to tests/r7/validity_sets/fixtures/mg929/

## Phase 2: Foundational

- [x] T003 [P] Python random.Random port with SHA-512 string seeding in include/midigenesis/analysis/py_random.h and src/analysis/py_random.cpp
- [x] T004 Stats port (Neumaier sum, mean, quantile7, median, spearman, percentile and cluster bootstrap, permutation test, BH, AUC, Cliff's delta, monotonicity, known groups) private to src/analysis/level_summary.cpp
- [x] T005 Register the new sources in the core library list (src/CMakeLists.txt) and reconfigure

## Phase 3: User Story 1 - check a frozen set (P1)

- [x] T006 [US1] E06/E60 make_cases and value comparison in include/midigenesis/analysis/case_sets.h and src/analysis/case_sets.cpp
- [x] T007 [US1] Level records from recorded results and from in-process plantings, level_manifest and freeze check in include/midigenesis/analysis/level_summary.h / src/analysis/level_summary.cpp
- [x] T008 [US1] `studio lab check-set` handler, catalog and registration in src/cli/studio_validity_sets.cpp, src/cli/studio_core.h, src/cli/studio_commands.cpp; `--recorded` option mapping in src/cli/studio_core.cpp
- [x] T009 [US1] core.r7_check_set (committed E06/E60 sets match, planted changes found, the in-process regeneration of the development songs matches levels-v2 and is a level_set_mismatch against v1 since MG-894, synthetic recorded freeze check equals Python) and core.r7_check_set_level_mismatch (pinned counts) in tests/r7/validity_sets/check_set_check.cpp
- [x] T010 [US1] cli.r7_check_set in tests/r7/validity_sets/check_set_cli.cmake (matches, differs, manifest_not_frozen, exits 2/3/4, no absolute paths)

## Phase 4: User Story 2 - level summaries (P1)

- [x] T011 [US2] signed_rho, song_rows, verdict, cluster_rows, metric_rows, controls and void in src/analysis/level_summary.cpp
- [x] T012 [US2] `validity levels --summary rho` dispatch (row song-optional, song still required without --summary) in src/cli/studio_validity.cpp and handler in src/cli/studio_validity_sets.cpp
- [x] T013 [US2] core.r7_levels_summary (song rows, metric rows and controls equal the goldens; planted control reported as holds and void; stats and random unit goldens) in tests/r7/validity_sets/check_set_check.cpp
- [x] T014 [US2] cli.r7_levels_summary in tests/r7/validity_sets/levels_summary_cli.cmake; register all five tests in tests/r7/validity_sets/validity_sets.cmake

## Phase 5: Polish

- [x] T015 Regenerate the studio catalog page and client wrapper (`cmake -DCLASS=catalogs -P cmake/goldens_update.cmake`) and run catalog parity tests
- [x] T016 Write specs/929-mg-929-studio-lab-check-set/equivalence.md (classes D, S, P; old/new per case)
- [x] T017 Run the feature regex, governance/docs tests and the full Release ctest through the build token

## Dependencies

T001 → T002 → T003/T004 → T005 → US1 (T006..T010) and US2 (T011..T014) → T015..T017. US2 reuses T007's records.

## Parallel Example

T003 and T006 touch disjoint files and can be written together.

## Implementation Strategy

US1 first (the freeze guard decides E43 M, E06 and E60 estimability), then US2.
