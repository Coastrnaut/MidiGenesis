# Tasks: MG-227 Harmonic progressions

**Input**: `specs/227-mg-227-harmonic-progressions/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-227`)

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_harmonic_progressions.cpp`: an independent decoder (notes -> spans: onsets, sounding pitch classes, lowest pitch class) and independent map rules per FR-003..FR-010 (root-interval sets {7,6}/{3,4}, chain dominant sevenths {0,4,7,10} with +7 roots, `classifyCadence` pairs, pedal bass, parallel-mode degree rule, semitone approach); map coverage (no gaps, "end > start, contiguous with the next span") and map == decoded notes for 8 strategies x 5 seeds x 4 contexts (FR-001, FR-002, SC-001); seed variety; rule matrix against each other plus `comp_block` and `pad_voice_led` (SC-002); typed errors (`harmony.no_harmony`, `harmony.infeasible` for a 60-70 register, a chain longer than the span, a 3-bar deceptive span) (SC-003); context chords unchanged (FR-012); registry contracts; baseline fingerprints (SC-004)
- [X] T003 Record the failing build in `.autonomy/evidence/MG-227/red-phase-build.log`

## Phase 3: User Story 1 - Pattern generators (P1)

- [X] T004 [US1] Declare `HarmonySpan`, `harmonicMap`, `registerHarmonicProgressionStrategies` in `include/midigenesis/generators/harmonic_progressions.h` per contracts/harmonic-progressions-api.md
- [X] T005 [US1] Implement the diatonic chord builder, root-motion maps (circle of fifths, descending thirds, ascending fifths), the secondary-dominant chain and the deceptive-cadence phrases in `src/generators/harmonic_progressions.cpp`
- [X] T006 [US1] Implement the renderer (MG-226 optimiser, root position, seeded first voicing; pedal variant) in `src/generators/harmonic_progressions.cpp`

## Phase 4: User Story 2 - Reharmonization (P1)

- [X] T007 [US2] Implement pedal point, modal interchange (parallel-mode degree, `rate`, at least one) and chromatic approach (midpoint split, +/-1 seeded) maps in `src/generators/harmonic_progressions.cpp`

## Phase 5: User Story 3 - Errors (P2)

- [X] T008 [US3] Typed errors `harmony.no_harmony`, `harmony.infeasible`, `harmony.unknown_strategy` in `src/generators/harmonic_progressions.cpp`

## Phase 6: Integration and polish

- [X] T009 Append `prog::registerHarmonicProgressionStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `164 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog/fixtures.json` and `docs/catalog/strategies.md` with `catalog_tool`
- [X] T010 Debug/Release/core builds and CTest with logs, exit codes and test counts in `.autonomy/evidence/MG-227/`
- [X] T011 Commit `feat(mg-227): ...` (no attribution lines)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 (single source file; no [P] tasks).

## Implementation strategy

MVP = the three root-motion generators with the decoder test, then chain and cadence, then the three reharmonizations.

## Phase 7: Convergence

- [X] T012 Align the `hp_pedal_point` parameter description in `specs/227-mg-227-harmonic-progressions/contracts/harmonic-progressions-api.md` with FR-006 (dominant pedal when `pedal` >= 0.5) per FR-006 (partial)
