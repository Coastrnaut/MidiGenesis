# Tasks: studio theory fixtures check, write-manifest, check-definitions (MG-926)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/theory-fixtures-check.md

## Phase 1: Setup

- [x] T001 Declare labelProblems, countProblems, checkV1, selfTestCheck, writeManifestV1, definitionsProblems, selfTestDefinitions in include/midigenesis/theory/fixtures.h

## Phase 2: Foundational

- [x] T002 Port docFromJson, jsonMatchKey, key_label_problems, label_problems (4 threads, path order) and count_problems to src/theory/fixtures_v1.cpp

## Phase 3: User Story 1 - Check the committed fixtures (P1)

- [x] T003 [US1] Port check() and self_test_check() (seven planted cases, Python list repr in messages) in src/theory/fixtures_v1.cpp
- [x] T004 [US1] Add the `theory fixtures check` row (--root, --no-regenerate, --self-test; outcome pass|fail; studio.io.inputs) in src/cli/studio_theory_fixtures.cpp

## Phase 4: User Story 2 - Check the frozen definitions (P1)

- [x] T005 [US2] Port pearson_scores, definitions_problems and the three self-test cases in src/theory/fixtures_v1.cpp
- [x] T006 [US2] Add the `theory fixtures check-definitions` row in src/cli/studio_theory_fixtures.cpp

## Phase 5: User Story 3 - Write the version 1 manifest (P2)

- [x] T007 [US3] Port write_manifest and summary (carried definitions, generator, test.regenerate) in src/theory/fixtures_v1.cpp
- [x] T008 [US3] Add the `theory fixtures write-manifest` row (--out, --overwrite, dry run, studio.validation.fixtures) in src/cli/studio_theory_fixtures.cpp

## Phase 6: Tests and polish

- [x] T009 Write tests/r7/theory_fixtures/r7_theory_fixtures_check.cpp (check pass without regeneration, planted byte reason, both self tests, definitions pass, write-manifest byte compare) and register core.r7_theory_fixtures_check in tests/r7/theory_fixtures/core_tests.cmake
- [x] T010 Write tests/r7/theory_fixtures/theory_fixtures_check_cli.cmake (both hosts, planted copy, usage, missing inputs) and register cli.r7_theory_fixtures in tests/r7/theory_fixtures/cli_tests.cmake
- [x] T011 Regenerate docs/lab/reference/cli/command-catalog.md and the scripts/experiments/studio.py client block; run the catalog governance tests
- [x] T012 Write specs/926-mg-926-studio-theory-fixtures-check/equivalence-log.md
- [x] T013 Add the MG-926 code to governance.r7_generator_independence if on main, else leave a marked open task for the lead — DONE by G5b (MG-927 branch feat/mg-927-929-validity-sets): src/theory/fixtures_v1.cpp and include/midigenesis/theory/fixtures.h are the "MG-924 theory fixtures" line of governance.r7_generator_independence (forbidden: theory/checkers*, theory/preprocess_v2, analysis/key_estimate, theory_reference headers and the checker/key-estimator entry points), with two planted cases (a checkers_harmony.h include and an estimateKeyWith( call), both reported; the test passes

## Dependencies

T001 -> T002 -> T003, T005, T007 -> T004, T006, T008 -> T009, T010 -> T011 -> T012, T013.
