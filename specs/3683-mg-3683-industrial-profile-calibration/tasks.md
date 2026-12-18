# Tasks: Industrial weight profile v2, calibrated beside v1 (MG-3683)

**Input**: spec.md, plan.md, data-model.md, contracts/, research.md, quickstart.md
**Tests**: requested by the spec (migration test, planted reproducibility, refusals).

## Phase 1: Setup

- [x] T001 Capture the pre-feature v1 values (metrics and composite, %.17g) of tests/fixtures/chart/funk-002.mgchart (funk) and industrial-035.mgchart (industrial, with and without --lead-title 035) from the current build into the migration test pins in tests/analysis/profile_calibration_check.cpp

## Phase 2: Foundational

- [x] T002 Extend WeightProfile with tolerances, scales, version, sha256 and declare termFit()/profileVersion() in include/midigenesis/analysis/analysis.h
- [x] T003 Route compositeScore through termFit (band rule `clamp(1 - max(0, |v - target| - tolerance) / scale, 0, 1)` only when a tolerance exists) in src/analysis/analysis.cpp
- [x] T004 [P] Use analysis::termFit for the headroom term score (FR-012a) in src/analysis/chart_headroom.cpp
- [x] T005 Add kind analysis.profile (embedded beside the guides) in cmake/MidiGenesisResources.cmake

## Phase 3: User Story 1 - Calibrate (P1)

- [x] T006 [US1] Declare split, type-7 quantiles, profile document read/write (mg.weight_profile/1) and calibrate() in include/midigenesis/analysis/profile_calibration.h
- [x] T007 [US1] Implement them in src/analysis/profile_calibration.cpp (split by sha256("<seed>:<title>"), first ceil(n/2) calibrate; terms = v1 positive-weight terms; exclude a term unknown on more than half the calibration split; equal weights; target median, tolerance IQR/2, scale max(IQR, 0.01); report v1/v2 check distributions) and add it to the mg_core sources
- [x] T008 [US1] Add `studio chart calibrate` per contracts/calibrate-cli.md in src/cli/studio/studio_chart.cpp
- [x] T009 [P] [US1] Core tests (quantiles, split, band rule, document round trip, malformed document refused) in tests/analysis/profile_calibration_check.cpp and tests/analysis/CMakeLists.txt
- [x] T010 [P] [US1] CLI test: planted charts calibrated twice byte-identical; refusals (usage, duplicate title, existing output) in tests/cli/chart_calibrate.cmake and tests/cli/CMakeLists.txt

## Phase 4: User Story 2 - Score with v2 beside v1 (P1)

- [x] T011 [US2] Load `industrial-v2` from the embedded resource in weightProfileFor and treat it like industrial in unpitchedSoundLane in src/analysis/analysis.cpp
- [x] T012 [US2] Add composite.profile_version and profile_sha256 (resource profiles) and their schema in src/analysis/chart_analysis.cpp
- [x] T013 [US2] Run the calibration on the 200 private charts (list in the scratchpad, seed 3683, FORMAT.md hash) and commit resources/analysis/profiles/industrial-v2.json with its MANIFEST row (analysis.profile.industrial-v2); keep the report and split for research outside the repository
- [x] T014 [US2] Migration test: v1 pins from T001 byte-identical; v2 composite of a planted chart equals the hand value in tests/analysis/profile_calibration_check.cpp

## Phase 5: User Story 3 - Refusals (P2)

- [x] T015 [US3] Refuse banded profiles in suggest with chart.suggest.banded "Banded profiles unsupported" in src/cli/suggest.cpp, with a test case in tests/cli

## Phase 6: Polish

- [x] T016 Regenerate goldens and catalogs (tools.catalog, chart analyze goldens, CLI catalog), free-text boundary rows and honesty entries for new outputs
- [x] T017 Targeted tests plus agent-ninja-product; commit

## Dependencies

T001 before T003. T002-T005 before US1-US3. T006-T008 before T013. T013 before T014 (v2 resource). US3 independent of US1.

## Implementation Strategy

MVP is US1+US2 (the guard rail and the profile). Parallel: T004, T009, T010.

## Amendment 003 (attempt 2)

Tasks T025-T034 live in [amendments/003.md](amendments/003.md).
