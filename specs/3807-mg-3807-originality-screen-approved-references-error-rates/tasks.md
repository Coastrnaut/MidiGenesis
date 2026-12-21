# Tasks: Originality screen with approved references and measured error rates (MG-3807)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/error-rates.md

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/originality_error_rates_check.cpp and tests/originality_error_rates.cmake with the 260 planted pairs (13 kinds, 20 of each, FR-009) from a fixed whole-number sequence and the command `measure` that prints the counts per mode and kind

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/analysis/originality_error_rates.h and src/analysis/originality_error_rates.cpp: published counts per mode, `errorRatesJson(mode, threshold)`

## Phase 3: User Story 1 - approved references with a version (P1)

**Independent test**: `backlog.r8_360.ac03_approved_reference_provenance`

- [ ] T003 [US1] Write case `provenance` in tests/core_standalone/originality_error_rates_check.cpp: an unapproved reference among approved ones is refused with its name in every mode; approved ones carry `version`, `version_source`, `approval` and `approved_by`; two texts of one name have different content versions
- [ ] T004 [US1] Add `version` and `approvedBy` to `ScreenSource` in include/midigenesis/analysis/originality_screen.h and write the record in src/analysis/originality_screen.cpp ("1 to 128 characters, one line"; else `screen.reference_record`)
- [ ] T005 [US1] Accept optional `version` and `approved_by` in the list of src/cli/studio/studio_screen.cpp and in the tool input of src/mcp/tools/inspection_tools.cpp

## Phase 4: User Story 2 - false hits and misses apart (P1)

**Independent test**: `backlog.r8_360.ac05_false_hits_and_misses`

- [ ] T006 [US2] Write case `rates` in tests/core_standalone/originality_error_rates_check.cpp: a new measurement equals the published counts for the three modes; both denominators, the threshold, the basis and the adjudication rule are in the report
- [ ] T007 [US2] Measure and set the published counts in src/analysis/originality_error_rates.cpp

## Phase 5: User Story 3 - the rates beside the hits (P1)

**Independent test**: `backlog.r8_360.ac06_error_rates_with_detector_version`

- [ ] T008 [US3] Write case `outputs`: the exported file (tests/core_standalone/originality_error_rates_check.cpp), and the command and the tool (tests/cli/studio/screen/r6_studio_screen.cmake, tests/core_standalone/r6_mcp_screen_check.cpp) carry the detector version and the rates; a caller's threshold gives `threshold_matches` false
- [ ] T009 [US3] Add `error_rates` to every report in src/analysis/originality_screen.cpp and to the output schema and the text of src/cli/studio/studio_screen.cpp and src/mcp/tools/inspection_tools.cpp

## Phase 6: Polish

- [ ] T010 Update tests/fixtures/r6_screen/golden_screen.json with the added fields only and add rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T011 Build mg_core_tests and midigenesis_studio_core; run the three tests and the regression list of quickstart.md
- [ ] T012 Take each rule out once, see its test fail and record it in specs/3807-mg-3807-originality-screen-approved-references-error-rates/quickstart.md

## Dependencies

T001 and T002 first; T004 after T003; T007 after T001 and MG-3806; T009 after T007; T010 to T012 last.

## Implementation strategy

Story 1 stands alone. Stories 2 and 3 land together: a rate without its place in the output helps nobody.
