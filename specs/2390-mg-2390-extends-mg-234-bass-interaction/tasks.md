# Tasks: MG-2390 Extends MG-234 Bass interaction

**Input**: specs/2390-mg-2390-extends-mg-234-bass-interaction/ (plan.md, spec.md, research.md, data-model.md, contracts/)
**Tests**: the feature is a test (ledger acceptance).

## Phase 1: Setup

- [x] T001 Confirm the residual in tests/unit/test_bass_interaction.cpp: propertyMatrixSeparatesStrategies compares only kIds and kExisting (bass strategies); note it in RESUME.md

## Phase 2: Foundational

- [x] T002 Add the three family lists of data-model.md (accompaniment 11, pads 3, arpeggio 14) and a separation helper (pairs that hold for every run, refused/empty counts per strategy, strategies with no notes; a refused run never counts as holding) in tests/unit/test_bass_interaction.cpp

## Phase 3: User Story 1 - bass evidence independent of other families (P1)

**Independent test**: backlog.r8_117.ac01 and backlog.r8_117.ac01_planted.

- [x] T003 [US1] Add slot crossFamilyIndependence in tests/unit/test_bass_interaction.cpp: 6 properties x 28 strategies x the 25 MG-234 runs; fails naming each pair that holds or each strategy with no notes; qInfo the contract's summary line
- [x] T004 [US1] Add slot crossFamilyPlanted in tests/unit/test_bass_interaction.cpp: the same helper with a vacuous property (always true) must report it holding for all 28 strategies
- [x] T005 [US1] Register backlog.r8_117.ac01 (crossFamilyIndependence) and backlog.r8_117.ac01_planted (crossFamilyPlanted) on mg_qt_tests test_bass_interaction in tests/qt/CMakeLists.txt (TIMEOUT 300, offscreen environment)

## Phase 4: Polish

- [x] T006 Add sorted rows (none needed: mg_qt_tests tests are not registered in the core build, as backlog.r8_270.ac01) to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops the new tests (check that test_bass_interaction itself is listed there first)
- [x] T007 Build mg_qt_tests through the token; run `ctest -R "^(backlog\.r8_117\.|test_bass_interaction$|governance\.(interface_index|r6_test_honesty)$)"`; confirm generators, goldens and fingerprints unchanged (`git diff --stat` shows tests only); remove RESUME.md at converge

## Dependencies

T001 -> T002 -> T003/T004 (same file, serial) -> T005 -> T006 -> T007.

## Implementation strategy

One story; MVP = T002-T005.

## Phase 5: Convergence

- [x] T008 Count refused and empty runs per strategy and name every strategy with refusals (id and count) in a qInfo line of crossFamilyIndependence in tests/unit/test_bass_interaction.cpp per FR-002 (partial)
