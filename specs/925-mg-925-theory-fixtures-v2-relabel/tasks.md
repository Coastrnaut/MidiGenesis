# Tasks: theory fixtures version 2 relabelling (MG-925)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/theory-fixtures-generate-v2.md

## Phase 1: Setup

- [x] T001 Add `V2Inputs`, `generateV2` and the fixed repository paths (kV1FixturesDir, kV2DefinitionsPath, kV2Amendment1Path, kV2Amendment2Path) to include/midigenesis/theory/fixtures.h

## Phase 2: Foundational

- [x] T002 Port truthy, notApplicable (NA_ORDER), family and v2Label to src/theory/fixtures_v1.cpp (version 2 section)

## Phase 3: User Story 1 - Regenerate the version 2 set (P1)

**Independent test**: core.r7_theory_fixtures_v2 compares 317 files with tests/r6/theory/fixtures-v2.

- [x] T003 [US1] Port relabelled (C1-C4, we-10c C3 correction), LABEL_FIXES_A1/apply_a1 and LABEL_FIXES_A2 in src/theory/fixtures_v1.cpp
- [x] T004 [US1] Port block_lines, NEW_PASSAGES (17, in order) and new_passage in src/theory/fixtures_v1.cpp
- [x] T005 [US1] Port the version 2 manifest (definitions, amendments, base manifest sha256, generator, files, set_sha256, counts) and generateV2 in src/theory/fixtures_v1.cpp
- [x] T006 [US1] Write tests/r7/theory_fixtures/r7_theory_fixtures_v2_check.cpp (317-file byte identity, planted tick change, repeatability) and register core.r7_theory_fixtures_v2 in tests/r7/theory_fixtures/core_tests.cmake
- [x] T007 [US1] Iterate until core.r7_theory_fixtures_v2 passes with 317 of 317 files identical

## Phase 4: User Story 2 - One command row, two versions (P2)

- [x] T008 [US2] Add `--version` (1|2) and `--root` to the generate row in src/cli/studio_theory_fixtures.cpp: read the inputs (exit 3 studio.io.inputs), refuse `--split test` and `--definitions` with version 2 (exit 2), write DIR/fixtures-v2/, result fields per the contract; catalog schema and an example
- [x] T009 [US2] Add version 2 cases to tests/r7/theory_fixtures/theory_fixtures_cli.cmake (both hosts, byte compare of manifest.json, refusals, missing input)
- [x] T010 [US2] Regenerate docs/lab/reference/cli/command-catalog.md and the scripts/experiments/studio.py client block; run the catalog governance tests

## Phase 5: Polish

- [x] T011 Write specs/925-mg-925-theory-fixtures-v2-relabel/equivalence-log.md (commit, 317/317, planted case)
- [x] T012 Add the version 2 code to governance.r7_generator_independence if on main, else leave a marked open task for the lead (shared with MG-924 T-item) — DONE by G5b (MG-927 branch feat/mg-927-929-validity-sets): src/theory/fixtures_v1.cpp and include/midigenesis/theory/fixtures.h are the "MG-924 theory fixtures" line of governance.r7_generator_independence (forbidden: theory/checkers*, theory/preprocess_v2, analysis/key_estimate, theory_reference headers and the checker/key-estimator entry points), with two planted cases (a checkers_harmony.h include and an estimateKeyWith( call), both reported; the test passes

## Dependencies

T001 -> T002 -> T003..T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011, T012. MG-924's generate row must exist (done).
