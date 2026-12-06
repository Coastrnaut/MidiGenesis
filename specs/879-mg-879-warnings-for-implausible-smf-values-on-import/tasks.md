# Tasks: Warnings for implausible SMF values on import (MG-879)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/warnings.md, quickstart.md
**Tests**: requested (SC-004 names two tests).

## Phase 1: Setup

- [X] T001 Register `core.r6_smf_plausibility` (mg_test_program(mg_core_tests r6_smf_plausibility_check core_standalone/r6_smf_plausibility_check.cpp), argument the repository root) in tests/CMakeLists.txt and `cli.r6_smf_plausibility_warnings` (cmake -P on midigenesis and midigenesis_ws) in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 include/midigenesis/midi/smf.h: `ImportWarning::value` ("empty for codes before MG-879"), the four threshold constants (10 and 1000 BPM, exponent 6, 1024 bars), `isPlausibilityWarning(code)` and `describeImportWarning(w)` per contracts/warnings.md

## Phase 3: User Story 2 - fixed, documented rules (P2, foundational for US1)

**Independent test**: `core.r6_smf_plausibility`

- [X] T003 [US2] Write tests/core_standalone/r6_smf_plausibility_check.cpp: in-memory SMF files at and one step beyond each threshold (tempo 60000/59999 and 6000000/6000001 us, numerator 1/0, exponent 6/7, 1024/1025 bars) give 0 and exactly 1 warning; two bad tempos give 2; numerator 0 with exponent 9 gives both; the imported song equals the import without the checks (tempo map, meters); every tracked .mid under the root outside tests/fixtures/r6/smf_plausibility gives 0; the committed planted files equal the bytes the test builds (mode `write DIR` writes them)
- [X] T004 [US2] src/midi/smf.cpp: the four checks in smfToComposition (tempo before setTempoMicros, not for us == 0; meter values read before the existing clamping; too_long after tracks are built from the bar of the last event tick); no change to imported values
- [X] T005 [US2] Generate tests/fixtures/r6/smf_plausibility/{tempo_1us,meter_num0,meter_den9,too_long}.mid with the test's write mode

## Phase 4: User Story 1 - named warnings on import (P1)

**Independent test**: `cli.r6_smf_plausibility_warnings`

- [X] T006 [US1] Write tests/cli/smf_plausibility/plausibility_warnings.cmake: each planted file through `midigenesis validate`, `midigenesis_ws import` (text) and `--json` gives exactly one line/entry with its code, `at track`/`at end tick`, `value`; a generated plausible song gives none
- [X] T007 [US1] src/workspace/legacy_import.cpp: plausibility codes one per value via describeImportWarning, others aggregated as today
- [X] T008 [US1] src/cli/main.cpp cmdValidate: plausibility codes print `warning <describe>`; other lines unchanged
- [X] T009 [US1] docs/cli/README.md: codes and thresholds (MG-879 note)

## Phase 5: Polish

- [ ] T010 Build, run the SC-004 line plus existing MIDI import tests (test_midi, core.smf_*, cli.validate*), keep logs in .autonomy/evidence/MG-879/

## Dependencies

T002 -> T003, T004 -> T005 -> T006; T007/T008 after T002. T010 last.
