# Tasks: Test parameterization and per-test temp isolation (MG-1034)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/checks.md, quickstart.md
**Prerequisite**: MG-1033 moves applied on the branch (multikey at tests/ai/multikey).

## Phase 1: Setup

- [x] T001 Save `--show-only=json-v1` of the build after MG-1033 as the before listing of the 17 cases (scratch) and their names in evidence/cases.txt

## Phase 2: Foundational (checks first)

- [x] T002 Write tests/governance/r8/test_families.cmake (check, reset refusing any DIR not named `test-temp`, 6-case self-test incl. crash containment) per contracts/checks.md
- [x] T003 Write tests/cmake/MidiGenesisParamTests.cmake (`mg_param_tests`, family list `<build>/test-families.tsv` written at include, per-case TEMP/TMP/TMPDIR `<build>/test-temp/<name>` then given ENVIRONMENT, FIXTURES_REQUIRED mg_test_temp, reset test registered once) and include it from tests/CMakeLists.txt after the runner helper
- [x] T004 Register governance.r8_test_families and governance.r8_test_families_selftest in tests/repo_check/batches/r8-g8.cmake

## Phase 3: User Story 1 - families with declared counts (P1)

- [x] T005 [US1] Convert album_checks, recheck, budget, smf and lab families in tests/core/CMakeLists.txt to `mg_param_tests` (program declarations unchanged)
- [x] T006 [US1] Convert the multikey family in tests/ai/multikey/multikey.cmake
- [x] T007 [US1] Reconfigure and build; compare before/after properties of the 17 cases into evidence/properties-compare.txt (names, commands, pass patterns equal; only ENVIRONMENT TEMP/TMP/TMPDIR and FIXTURES_REQUIRED added)

## Phase 4: User Story 2 - isolation (P1)

- [x] T008 [US2] Run the 17 cases, governance.r8_test_temp_reset, governance.r8_test_families and its self-test into evidence/run.txt
- [x] T009 [US2] Negatives into evidence/negatives.txt: self-test fault log (crash child non-zero, healthy files unchanged, leftovers removed) and a planted wrong pass pattern on one album case (scratch configure) failing alone

## Phase 5: Polish

- [x] T010 evidence/changed-files.txt: only tests/ files and this spec folder changed; no product, history, pinned or out/ file

## Dependencies
T001 -> T002 -> T003 -> T004 -> T005, T006 -> T007 -> T008 -> T009 -> T010.

## Phase 6: Convergence

- [ ] T011 Plant a failure in one album case only (override core.r6_album_palette pass pattern after the family call), run the three album cases and record exactly 1 failing and 2 passing in evidence/negatives.txt, then revert per SC-003 (partial)
