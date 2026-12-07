# Tasks: studio theory fixtures generate (MG-924)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/theory-fixtures-generate.md

Tests are required by the spec (SC-004): core.r7_theory_fixtures_v1 and cli.r7_theory_fixtures_generate.

## Phase 1: Setup

- [x] T001 Create the public header include/midigenesis/theory/fixtures.h (FileMap, Generated, generateV1, setHash, canonical dump helpers; includes only core headers)
- [x] T002 Create tests/r7/theory_fixtures/tests.cmake (done as core_tests.cmake and cli_tests.cmake) and include it with one line each from tests/core/CMakeLists.txt and tests/cli/CMakeLists.txt

## Phase 2: Foundational (the port)

- [x] T003 Port tables, small helpers, finding/match_key and the exhaustive detector (validity.py `detect`, sections 2-11) to src/theory/fixtures_v1.cpp
- [x] T004 Port Plant, Passage, step_events, voicings, candidates, search and base_passage/set_chords to src/theory/fixtures_v1.cpp
- [x] T005 Port make_plant (every case, Python dict order and the pf.crossed fall-through), CASES, CASE_TEXTURES, applicable and build_rule_passage to src/theory/fixtures_v1.cpp
- [x] T006 Port walk, block, melody_notes, key_progression, build_key_passage and other_key to src/theory/fixtures_v1.cpp
- [x] T007 Port note_list, smf_bytes, mgl_text, emit, plan_split, make_item, worked_examples and generate (at most 4 threads, plan-order assembly) to src/theory/fixtures_v1.cpp

## Phase 3: User Story 1 - dev split byte-identical (P1)

**Independent test**: dev regeneration equals tests/r6/theory/fixtures/dev byte for byte.

- [x] T008 [US1] Write tests/r7/theory_fixtures/r7_theory_fixtures_v1_check.cpp: dev split vs committed files and manifest dev.files / dev.set_sha256; thread count 1 vs 4 equal
- [x] T009 [US1] Build and run core.r7_theory_fixtures_v1 (dev part) until every file matches; record mismatches fixed in equivalence-log.md

## Phase 4: User Story 2 - test split hashes (P1)

**Independent test**: test regeneration's 40 group hashes and set hash equal the manifest.

- [x] T010 [US2] Extend r7_theory_fixtures_v1_check.cpp with the test split vs manifest test.groups and test.set_sha256, plus the planted flipped byte that must change a group hash
- [x] T011 [US2] Run it and record the result and run time in specs/924-mg-924-studio-theory-fixtures-generate/equivalence-log.md

## Phase 5: User Story 4 - studio command (P2)

**Independent test**: cli.r7_theory_fixtures_generate passes; catalog governance tests pass.

- [x] T012 [US4] Implement src/cli/studio_theory_fixtures.cpp: `theory fixtures generate` (params split enum dev|test required, out required, definitions, overwrite; songOptional; exit codes 0,1,2,3,7; result schema mg.studio.theory_fixtures_generate/1; dry run writes nothing)
- [x] T013 [US4] Declare and register addTheoryFixturesCommands in src/cli/studio_core.h and src/cli/studio_commands.cpp
- [x] T014 [US4] Write tests/r7/theory_fixtures/theory_fixtures_cli.cmake (cli.r7_theory_fixtures_generate): dev generate via midigenesis_ws equals manifest set hash; usage error exit 2; missing out exit 3; existing exit 7; dry run writes nothing; result has no scratch path; two runs equal
- [x] T015 [US4] Regenerate docs/lab/reference/cli/command-catalog.md, docs/cli catalog files and the generated api block in scripts/experiments/studio.py

## Phase 6: User Story 3 - independence (P2)

- [x] T016 [US3] After merging main: add src/theory/fixtures_v1.cpp and include/midigenesis/theory/fixtures.h to governance.r7_generator_independence's list if G5b's test is on main, and run it (including its planted case); otherwise leave a marked open task for the lead in equivalence-log.md — DONE by G5b (MG-927 branch feat/mg-927-929-validity-sets): src/theory/fixtures_v1.cpp and include/midigenesis/theory/fixtures.h are the "MG-924 theory fixtures" line of governance.r7_generator_independence (forbidden: theory/checkers*, theory/preprocess_v2, analysis/key_estimate, theory_reference headers and the checker/key-estimator entry points), with two planted cases (a checkers_harmony.h include and an estimateKeyWith( call), both reported; the test passes

## Phase 7: Polish

- [x] T017 Run the governance/docs ctest subset and the full Release ctest through the build token; record counts in equivalence-log.md

## Dependencies

T001 -> T003..T007 -> T008/T009 -> T010/T011; T012..T015 after T007; T016 after a main merge; T017 last.
Parallel: T012/T014 (CLI) can be written while T009 iterates on byte mismatches.

## Implementation strategy

MVP = US1 (dev split identical); then US2, the command, independence and polish.
