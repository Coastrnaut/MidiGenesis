# Tasks: MG-228 Tonal motion

**Input**: `specs/228-mg-228-tonal-motion/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-228`)

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_tonal_motion.cpp` with an independent key model (natural scales, diatonic triads, closely related keys) and decoder: plan coverage ("contiguous" segments, one chord per bar), one cadence boundary per key segment at its final tonic with V/V7 -> I (FR-001, FR-002), diatonic membership with the clarified exceptions, home opening (FR-003), the six strategy rules (FR-004..FR-009), notes == plan (FR-011) for 6 x 5 seeds x 4 contexts with seed variety (SC-001), rule matrix against each other and `hp_circle_of_fifths`, `hp_secondary_dominant_chain` (SC-002), typed errors (5 bars, 60-70 register, Dorian key) (SC-003), context chords unchanged, registry contracts, timing, baseline fingerprints (SC-004)
- [X] T003 Record the failing build in `.autonomy/evidence/MG-228/red-phase-build.log`

## Phase 3: User Story 1 - Modulations (P1)

- [X] T004 [US1] Make the MG-227 renderer public as `prog::renderHarmonicMap(in, rng, map, pedal, extra)` in `include/midigenesis/generators/harmonic_progressions.h` and `src/generators/harmonic_progressions.cpp` without changing rng consumption (hp_* fixtures unchanged)
- [X] T005 [US1] Declare `KeySegment`, `CadenceBoundary`, `TonalPlan`, `tonalPlan`, `registerTonalMotionStrategies` in `include/midigenesis/generators/tonal_motion.h` per contracts/tonal-motion-api.md
- [X] T006 [US1] Implement the key model, home opening, cadence bookkeeping and the pivot, common-tone, direct and sequential plans in `src/generators/tonal_motion.cpp` (common tone held through the renderer's extra edge rule)

## Phase 4: User Story 2 - Tonicization and return (P1)

- [X] T007 [US2] Implement the tonicization and return-to-tonic plans in `src/generators/tonal_motion.cpp`

## Phase 5: User Story 3 - Errors (P2)

- [X] T008 [US3] Typed errors `tonal.infeasible`, `tonal.unsupported_key`, `tonal.unknown_strategy` in `src/generators/tonal_motion.cpp`

## Phase 6: Integration and polish

- [X] T009 Append `tonal::registerTonalMotionStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `170 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog` with `catalog_tool`; update strategy counts in `docs/guides/engines.md` and `docs/guides/tutorial.md`
- [X] T010 Debug/Release/core builds and CTest with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-228/`
- [X] T011 Commit `feat(mg-228): ...` (no attribution lines)

## Dependencies

Serial T001 -> T011 (T004 touches MG-227 files; T005-T008 share one source file).

## Implementation strategy

MVP = pivot modulation with plan validation, then the other modulations, then tonicization/return, then errors.

## Phase 7: Convergence

- [X] T012 Record in `.autonomy/evidence/MG-228/notes.txt` that the rule matrix covers the six tm_* strategies (SC-002) and that the `hp_*` comparison named in T002 does not apply, because hp_* outputs carry no tonal plan to evaluate per T002 / SC-002 (partial)
