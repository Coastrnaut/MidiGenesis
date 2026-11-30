# Tasks: MG-260 Harmonic descriptors

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `HarmonicSettings`, `harmonicSettingsFrom`, `computeHarmonicDescriptors` in include/midigenesis/analysis/metric_registry.h (tensions: "sorted unique intervals 0..11 above the chord root")

## Phase 2: Foundational

- [X] T002 Declare `harmonicSpecs()` and `computeHarmonicMetrics(c, settings)` in src/analysis/metric_families.h

## Phase 3: User Story 1 - Notes on the harmony (P1)

**Independent test**: one-bar fixture 2/7 vs baseline 1.0; ninth declared -> 1.0; appoggiatura melody 0.75.

- [X] T003 [US1] Write failing tests `registered`, `chordToneDurationAndIntentionalTensions`, `accentedNonChordToneResolution` in tests/unit/test_metric_harmonic.cpp
- [X] T004 [P] [US1] Add the harmonic section to tests/oracles/metric_family_oracle.py
- [X] T005 [US1] Record the failing build to .autonomy/evidence/MG-260/red-phase-build.log
- [X] T006 [US1] Implement chord_tone_duration and accented_nct_resolution with tension handling and metadata parsing (malformed/out-of-range ignored) in src/analysis/metric_harmonic.cpp; append to the registry and computeExtendedMetrics in src/analysis/metric_registry.cpp

## Phase 4: User Story 2 - Progression (P1)

**Independent test**: I IV V I I IV V I -> 0.75, 2/9, 0.9182958 bits, 1.0; half/deceptive/plagal/none -> 1/1/1/0.

- [X] T007 [US2] Write failing tests `progressionDescriptors`, `cadenceTypesBeyondTonicEndings`, `transpositionInvariance` in tests/unit/test_metric_harmonic.cpp
- [X] T008 [US2] Implement chord merging, change_rate ("min(1, raw/4)"), common_tone_retention, progression_entropy ("raw/log2 12"), cadence_coverage in src/analysis/metric_harmonic.cpp

## Phase 5: User Story 3 - Unknowns (P2)

- [X] T009 [US3] Write failing test `unknownHandling` in tests/unit/test_metric_harmonic.cpp
- [X] T010 [US3] Ensure unknown rules per data model in src/analysis/metric_harmonic.cpp

## Phase 6: Polish

- [X] T011 Regenerate docs/metrics/metric-catalog.md and metric-registry.json; add the harmony.ext section (including the harmonic-rhythm-variance substitution and tension usage) to docs/metrics/round2-families.md
- [X] T012 Run full native gates into .autonomy/evidence/MG-260/ (baseline 0 differences, oracle 0 mismatches)
- [X] T013 Commit `feat(mg-260): ...` without attribution trailers

## Dependencies

T001-T002 → US1 → US2 → US3 → polish; T003/T007/T009 written together before T005.

## Parallel opportunities

T004 alongside T003.

## Implementation strategy

MVP = US1 with tension settings; then progression descriptors; then unknown hardening.
