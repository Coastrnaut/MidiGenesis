# Tasks: MG-245 Narrative energy planning

**Input**: `specs/245-mg-245-narrative-energy-planning/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-245`) and create `specs/245-mg-245-narrative-energy-planning/`

## Phase 2: Foundational (tests first)

- [X] T002 Write model oracles in `tests/unit/test_narrative_energy.cpp`: onsets "clamp(round(t N), 1, N)", velocity "40 + round(80 t)", highest rank "round(t (P - 1))", bar position, piecewise interpolation and clamping by hand; the bound "(1 / N + 1 / 160 + 1 / (2 (P - 1))) / 3" over 1001 targets x N {6, 8, 12} x P {8, 18, 19} (FR-001, SC-001)
- [X] T003 Add target-curve oracles in `tests/unit/test_narrative_energy.cpp`: each curve equals one independently computed parameterisation (all combinations) for K in {8, 24} x 10 seeds; shapes (late single peak, monotone release >= 0.85 to <= 0.25, staged density with constant dynamics and register, >= 2 rising peaks at K = 24); unknown id -> `energy.unknown_strategy` (FR-002..FR-006, SC-001)
- [X] T004 Add contexts, generic checks (span, register, diatonic, monophonic, velocity, ends at span end) (FR-007), per-bar target matching from the notes and even onsets, energy within the bound of the registry substream's target, 5 x 5 seeds x 5 contexts with >= 2 distinct outputs, matrix vs the other four and `riser_build`, `contour_arch`, `expect_phrase_arch`, `rg_alternating_density`, `drums_ambient_pulse`, `pad_evolving_sparse` (FR-009, SC-002) in `tests/unit/test_narrative_energy.cpp`
- [X] T005 Add registry contracts (category `energy`, role Lead, version 1), typed errors (3 bars, span 11, > 8192 steps, unknown id) (FR-008), locked chords read only, baseline (FR-010) in `tests/unit/test_narrative_energy.cpp`
- [X] T006 Build and record the failing build in `.autonomy/evidence/MG-245/red-phase-build.log` (exit code included)
- [X] T007 Declare the model, curves and strategy entry points in `include/midigenesis/generators/narrative_energy.h` per contracts/narrative-energy-api.md

## Phase 3: User Story 1 - Energy model (P1)

- [X] T008 [US1] Implement `barPosition`, `piecewiseLinear`, `onsetsFor`, `velocityFor`, `highestRankFor`, `realisationBound` in `src/generators/narrative_energy.cpp` (FR-001)

## Phase 4: User Story 2 - Five planned curves (P1)

- [X] T009 [US2] Implement `targetCurve` for the five ids (seeded draws first) in `src/generators/narrative_energy.cpp` (FR-002..FR-006)
- [X] T010 [US2] Implement the per-bar realisation and `narrativeEnergyStrategy` with validation ("bars >= 4", span, budget) and registration in `src/generators/narrative_energy.cpp` (FR-007, FR-008, FR-010)

## Phase 5: User Story 3 - Failures, provenance, history (P1)

- [X] T011 [US3] Append `ne::registerNarrativeEnergyStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `260 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-010)
- [X] T012 [US3] Add the MG-245 entry (existing S009, S062, S011) to `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py` (FR-010)
- [X] T013 [US3] Verify the `docs/catalog/fixtures.json` diff only adds `ne_*` entries and the count (SC-003)

## Phase 6: Polish and evidence

- [X] T014 Commit `feat(mg-245): ...` (no attribution lines)
- [X] T015 Feature check (lead workflow change): Debug and Release builds (/W4 /WX), `ctest --preset windows-msvc-release -R` the feature tests, core-only build and `ctest --preset windows-msvc-core-debug -R` the feature tests; save output to `.autonomy/evidence/MG-245/feature-check.log`

## Dependencies

Serial T001 -> T015; T002-T006 before T007-T010; T011 after all strategies; T015 after T014.

## Parallel opportunities

T012 (research docs) is independent of T008-T010.

## Implementation strategy

MVP = energy model with oracles (US1), then curves and realisation (US2), then integration and gates (US3).

## Phase 7: Convergence

- [X] T016 Assert in `tests/unit/test_narrative_energy.cpp` the delayed-climax shape (peak bar >= 3K/5, non-decreasing before, non-increasing after) and the release shape (non-increasing, start >= 0.85 - bound, end <= 0.25 + bound) on the energy read from the notes over 5 seeds x 5 contexts per US2/AC3 and US2/AC5 (partial)
