# Tasks: Round 6 Python test folders to CTest (MG-866)

**Input**: specs/866-mg-866-round-6-python-test-folders-to-ctest-claims-docs/ (plan.md, spec.md, research.md, data-model.md, contracts/subcommands.md)

## Phase 1: Setup

- [ ] T001 Record the base `ctest --preset agent-ninja-release -N` name list in .autonomy/evidence/MG-866/ctest-names-before.txt
- [ ] T002 Copy the seven Python sources at the base commit to build/mg866-parity/old/ (scratch, gitignored) for side-by-side parity runs

## Phase 2: Foundational

- [ ] T003 Create tests/repo_check/batches/mg-866.cmake with the batch-local job test function (pattern of tests/repo_check/batches/r6-291.cmake) and an empty parity record tests/repo_check/parity/mg-866.json (`batch` "MG-866")

## Phase 3: User Story 1 + 2 - ports with parity (P1)

Each port: subcommand file, self-test cases equal to the Python planted cases, parity run (current tree + planted) BEFORE the deletion (FR-004; analyze F1), then registration switch and deletion in one commit.

- [ ] T004 [P] [US1] Port tests/r6/claims_docs/check_claims_docs.py to tools/repo_check/checks/claims_docs.cpp (`claims-docs readme-status|loopback|engines|spec215|evidence`); register the four names in tests/repo_check/batches/mg-866.cmake; delete tests/r6/claims_docs/check_claims_docs.py and tests/r6/claims_docs/claims_docs.cmake and its include
- [ ] T005 [P] [US1] Port tests/r6/style_bands/check_style_band_sources.py to tools/repo_check/checks/style_band_sources.cpp; switch governance.r6_style_band_sources in tests/governance/CMakeLists.txt to the batch list; delete the .py
- [ ] T006 [P] [US1] Port tests/r6/fixture_manifest/draw_targets.py (tools/repo_check/checks/py_random.h, draw_targets.cpp) with a byte-identical redraw of tests/fixtures/r6/main/sidecars/main-NN.targets.json
- [ ] T007 [US3] Port tests/r6/holdout_sealed/check_holdout_sealed.py, repo_files.py and seal_holdout.py to tools/repo_check/checks/holdout_sealed.cpp (+ holdout_seal.h); planted holdout roots only; register governance.r6_holdout_sealed (job test for git reads)
- [ ] T008 [US1] Port tests/r6/fixture_manifest/check_fixture_manifest.py to tools/repo_check/checks/fixture_manifest.cpp (uses holdout_seal.h and draw-targets); register governance.r6_fixture_manifest; delete the folder's .py files
- [ ] T009 [P] [US4] Port tests/r6/hardening/check_journey_record_hygiene.py to tools/repo_check/checks/journey_hygiene.cpp (job protocol: mg_core_tests round5_journeys_check, the MG-869c harness for the process journey); register governance.round5_journey_record_hygiene
- [ ] T010 [P] [US1] Port tests/r6/hardening/derive_known_answers.py to tools/repo_check/checks/known_answers.cpp (`--check|--write`; selfTest checks tests/fixtures/r6/hardening/expressive_known_answers.json and groove_known_answers.json); delete the folder's .py files
- [ ] T011 [P] [US4] Port tests/cli/studio/core/studio_cli_check.py to tools/repo_check/checks/studio_cli.cpp (job protocol); register cli.r6_studio_core, cli.r6_studio_deterministic, cli.r6_studio_core_host_parity; remove the Python registration in tests/cli/CMakeLists.txt
- [ ] T012 [US1] Move tests/r6/critique/stored/stored_subset.py and test_critique_stored_corpus.py to tests/r6/corpus/critique_stored/ (paths to manifest.json unchanged) and repoint governance.r6_critique_stored_corpus
- [ ] T013 [US2] Collect the parity results recorded by T004-T011 (each run before its deletion) into tests/repo_check/parity/mg-866.json and .autonomy/evidence/MG-866/parity.md

## Phase 4: Polish

- [ ] T014 Remove the seven MG-866 temporary entries in tools/repo_check/checks/no_python_tooling.cpp (and its self-test expectations)
- [ ] T015 Update live references to deleted scripts (guides, CMake comments; not docs/lab, specs, .autonomy)
- [ ] T016 Record the after name list and the diff in .autonomy/evidence/MG-866/ctest-names.diff (must be empty)
- [ ] T017 Run the anchored ctest line of SC-005 and fix failures

## Dependencies

T001-T003 first. T006 before T008; T007 before T008 (shared header). T004, T005, T009, T010, T011, T012 independent.
T013 after all ports; T014-T017 last.

## Parallel example

T004, T005, T006, T009+T010, T011 touch disjoint files and can be written in parallel (separate build trees).

## Strategy

MVP: T004 (the two acceptance-named tests). Then the remaining ports one commit each.
