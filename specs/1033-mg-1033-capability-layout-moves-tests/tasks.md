# Tasks: Capability layout moves of tests (MG-1033)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/checks.md, quickstart.md

## Phase 1: Setup

- [x] T001 Build the slot Release tree with predecessors merged and save `ctest -N` names to evidence/ctest-before-names.txt and `--show-only=json-v1` to evidence/ctest-before.json (build/test token)

## Phase 2: Foundational

- [x] T002 Write the folder census (one disposition per folder under tests/r6 and tests/r7, blockers with the naming record, research R1) to evidence/census.tsv
- [x] T003 List the moved tests (tests whose command, working directory or registration backtrace names a move-map folder, research R3) to evidence/moved-tests.txt and run them before the moves into evidence/run-before.txt (test token)

## Phase 3: User Story 2 - Stale test-path check (P1, built first)

**Independent test**: governance.r8_test_paths passes with an empty map; its self-test reports 6 cases.

- [x] T004 [US2] Write tests/governance/r8/test_paths.cmake per contracts/checks.md (prunes `.git`, `.claude`, `build`, `node_modules`, root `out`, `r6-holdout*` any case before descending; self-test of 6 planted cases)
- [x] T005 [US2] Create tests/governance/r8/test-moves.tsv (header and comments only) and register governance.r8_test_paths and governance.r8_test_paths_selftest in tests/repo_check/batches/r8-g8.cmake, included next to r8-g7.cmake

## Phase 4: User Story 1 - Moves (P1)

**Independent test**: name list equal; moved tests' results equal.

- [x] T006 [US1] Pure `git mv` commit of the 13 folders of the data-model move map (tests/r7/{analysis_outputs,corpus,lab,plan,smf,theory_fixtures}, tests/r6/{album_checks,audit,budget,multikey,recheck,revision,semantic_merge})
- [x] T007 [US1] Update every active consumer (tests/CMakeLists.txt, tests/cli/CMakeLists.txt, tests/core/CMakeLists.txt, tests/governance/**, tests/fixtures/runtime-pins/record.cmake, tests/r6/end_user_paths/honesty-reasons.json, moved files' own self-references, tools/repo_check/checks/* if any), full and relative forms; add the 13 rows to tests/governance/r8/test-moves.tsv
- [x] T008 [US1] Add catalog origin rows for the new folders to tests/governance/r8/catalog_taxonomy.tsv (research R4)
- [x] T009 [US1] Reconfigure and build; save evidence/ctest-after-names.txt and ctest-after.json; compare names (equal) and moved tests' properties (equal after old->new path replacement) into evidence/list-compare.txt
- [x] T010 [US1] Run the moved tests after the moves into evidence/run-after.txt (same results as run-before), plus governance.r8_test_paths*, governance.r8_capability_catalog*, ^(governance|docs)\. targeted set

## Phase 5: User Story 2 negatives and User Story 3 census

- [x] T011 [US2] Negatives into evidence/negatives.txt: planted stale reference in a scratch copy of the tree (check fails naming file:line), planted mutant in one moved test (test fails), both reverted
- [x] T012 [US3] Finalise evidence/census.tsv with the moved rows and evidence/move-map.tsv copy; record the catalog capability changes in evidence/catalog-diff.txt

## Phase 6: Polish

- [x] T013 Confirm no edit under src/, docs/, specs/ (other than this folder), .autonomy/, out/, pins manifest, recorded archives (`git diff --stat` against the base, evidence/changed-files.txt)

## Dependencies

T001 -> T002, T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013. T002 and T003
can run in parallel; T004 can be written while T003 runs.

## Implementation strategy

MVP: US2 check plus US1 moves of the Round 7 folders; Round 6 folders in the same move commit since the method is
identical.

## Implement status (2026-12-10)

Checklists: refactor.md 21/21, requirements.md 16/16. Tasks 13/13 done. Validation: governance.r8_test_paths OK 13 moves;
before/after names 2105 -> 2108 (+3 MG-1034 tests, 0 removed); 51 moved tests with 0 property differences; every test
that passed before the moves passes after (evidence/run-compare.txt); negatives fail as planted (evidence/negatives.txt).

## Phase 8: Convergence

- [x] T014 Add a taxonomy row with origin for each of the 10 remaining new folders in tests/governance/r8/catalog_taxonomy.tsv (only 3 registration folders have one) and re-run the catalog diff per FR-008 (partial)
- [x] T015 Record in specs/1033-mg-1033-capability-layout-moves-tests/evidence/compare.txt that the 3 added names are MG-1034's registrations and the moves alone add and remove 0 names per SC-001 (partial)
