# Tasks: MG-242 Spectral and acoustic mappings

**Input**: `specs/242-mg-242-spectral-and-acoustic-mappings/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-242`) and create `specs/242-mg-242-spectral-and-acoustic-mappings/`

## Phase 2: Foundational (tests first)

- [X] T002 Write reference oracles in `tests/unit/test_spectral_mappings.cpp`: f(69) = 440, f(60) = 261.6256, one semitone = 2^(1/12); quantize of 3 f(m) = m + 19 with +1.955 cents; |cents| <= 50 over a sweep of 2000 frequencies and note recomputed by an independent formula; `partialFrequency(f0, n, 0)` = n f0 and stiff partials equal an independently written n f0 sqrt(1 + B n^2); beat of 440/441 Hz = 1; `modeShape` against sin; admissible lists recomputed independently ("|cents| <= 30", in register, first per note, n <= 64) (FR-001, SC-001)
- [X] T003 Add contexts, generic checks (span, register, grid, monophonic, velocity 1-127) (FR-007), five structural properties per spec US2 with independent recomputation, 5 x 5 seeds x 5 contexts with >= 2 distinct outputs, matrix vs the other four and `harmonic_series_melody`, `shepard_ascent`, `rg_cross_rhythm`, `polyrhythm_layers`, `fourier_contour`, `contour_wave` (FR-002..FR-006, FR-009, SC-002) in `tests/unit/test_spectral_mappings.cpp`
- [X] T004 Add registry contracts (category `spectral`, role Lead, version 1), typed errors (1 bar, span 11, > 8192 steps, low 20 without a fundamental, unknown id) (FR-008), locked chords read only, baseline (FR-010) in `tests/unit/test_spectral_mappings.cpp`
- [X] T005 Build and record the failing build in `.autonomy/evidence/MG-242/red-phase-build.log` (exit code included)
- [X] T006 Declare computations, fixtures and strategy entry points in `include/midigenesis/generators/spectral_mappings.h` per contracts/spectral-mappings-api.md

## Phase 3: User Story 1 - Reference computations (P1)

- [X] T007 [US1] Implement `noteFrequency`, `quantize`, `partialFrequency`, `admissiblePartials`, `virtualFundamental`, `modeShape`, `beatFrequency` and fixture accessors in `src/generators/spectral_mappings.cpp` (FR-001; tolerance "30 cents", "n <= 64")

## Phase 4: User Story 2 - Strategies (P1)

- [X] T008 [US2] Implement grid/validation and `sa_partial_ranking`, `sa_inharmonic_partials` in `src/generators/spectral_mappings.cpp` (FR-002, FR-003, FR-007, FR-008)
- [X] T009 [US2] Implement `sa_modal_contour`, `sa_interference_rhythm`, `sa_beat_accents` in `src/generators/spectral_mappings.cpp` (FR-004..FR-006)

## Phase 5: User Story 3 - Failures, provenance, history (P1)

- [X] T010 [US3] Append `sac::registerSpectralMappingStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `252 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-010)
- [X] T011 [US3] Add S112-S113 to `docs/research/sources.json`, `docs/research/source-register.md` (totals, category counts, MG-242 feature-map row) and `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py` (FR-010)
- [X] T012 [US3] Verify the `docs/catalog/fixtures.json` diff only adds `sa_*` entries and the count (SC-003)

## Phase 6: Polish and evidence

- [X] T013 Commit `feat(mg-242): ...` (no attribution lines)
- [X] T014 Debug/Release/core gates on the clean committed tree with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-242/`

## Dependencies

Serial T001 -> T014; T002-T005 before T006-T009; T010 after all strategies; T014 after T013.

## Parallel opportunities

T011 (research docs) is independent of T007-T009.

## Implementation strategy

MVP = reference computations with oracles (US1), then strategies (US2), then integration, register and gates (US3).

## Phase 7: Convergence

- [X] T015 Assert in `tests/unit/test_spectral_mappings.cpp` that every 12-semitone register with low 35..115 and every root pitch class yields at least 3 harmonic and at least 2 stiff-string admissible partials (all fixture B), so the "too few admissible partials" error is a defensive branch; record this in `.autonomy/evidence/MG-242/notes.txt` per US3.1 / FR-008 (partial)
