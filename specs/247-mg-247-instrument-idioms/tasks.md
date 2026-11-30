# Tasks: MG-247 Instrument idioms

**Input**: `specs/247-mg-247-instrument-idioms/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-247`) and create `specs/247-mg-247-instrument-idioms/`

## Phase 2: Foundational (tests first)

- [X] T002 Write range, tuning and fingering oracles in `tests/unit/test_instrument_idioms.cpp`: ranges "piano 21-108, violin section 55-103, guitar 40-76", tuning "40 45 50 55 59 64", fingerable {41, 47, 52} and {40, 55, 64}, not fingerable {40, 41} and {41, 58, 71} (FR-001)
- [X] T003 Add contexts (fixture 4/4, E major 3/4, D minor 6/8, 60-72, G major without harmony), generic checks (span, effective register, diatonic, velocity) and independent idiom checkers for the five strategies over 5 seeds x 5 contexts with >= 2 distinct outputs (FR-002..FR-007, SC-001) in `tests/unit/test_instrument_idioms.cpp`
- [X] T004 Add the property matrix vs the other four and `comp_block`, `vl_spacing_targets`, `at_stride`, `call_response`, `contour_arch`, `ot_antiphonal` (FR-009, SC-002) in `tests/unit/test_instrument_idioms.cpp`
- [X] T005 Add registry contracts (category `idiom`, roles, version 1), typed errors (effective span < 12, 1/4 meter, divisi without top pitch, > 8192 steps, unknown id) (FR-008), locked chords read only and baseline (FR-010) in `tests/unit/test_instrument_idioms.cpp`
- [X] T006 Build and record the failing build in `.autonomy/evidence/MG-247/red-phase-build.log` (exit code included)
- [X] T007 Declare ranges, tuning, `fingerable` and entry points in `include/midigenesis/generators/instrument_idioms.h` per contracts/instrument-idioms-api.md

## Phase 3: User Story 1 - Keyboard and string idioms (P1)

- [X] T008 [US1] Implement common validation ("span >= 12" of E, ">= 2 beats per bar", "<= 8192 half-beat steps"), `instrumentRange` and `ii_piano_hands` (LH velocity 70, RH velocity 88, hand span <= 12, LH below RH, inversion exception) in `src/generators/instrument_idioms.cpp` (FR-001, FR-002, FR-007, FR-008)
- [X] T009 [US1] Implement `ii_string_divisi` (k_b in {1, 2, 3}, spacing 3-12, top walk over [E.low + 12, E.high], velocity 84) in `src/generators/instrument_idioms.cpp` (FR-003)

## Phase 4: User Story 2 - Guitar voicings (P1)

- [X] T010 [US2] Implement `fingerable` and `ii_guitar_voicing` (windows 1..9, candidates >= 3 notes ascending in string order, uniform draw per beat, cache per chord, `idiom.infeasible` when no voicing) in `src/generators/instrument_idioms.cpp` (FR-004)

## Phase 5: User Story 3 - Wind and brass breathing (P1)

- [X] T011 [US3] Implement `ii_wind_breath` (phrases {8, 10, 12, 14, 16} half beats, one half-beat rest, leaps <= 7, velocities 84 / 72) and `ii_brass_call_response` (call upper half velocity 100, response lower half velocity 80 with identical rhythm, bar ends h early) in `src/generators/instrument_idioms.cpp` (FR-005, FR-006)

## Phase 6: User Story 4 - Failures, provenance, history (P1)

- [X] T012 [US4] Register the five strategies and append `ii::registerInstrumentIdiomStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `271 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, `README.md` (FR-010)
- [X] T013 [US4] Add the MG-247 entry (existing S060, S061) to `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py` (FR-010)
- [X] T014 [US4] Verify the `docs/catalog/fixtures.json` diff only adds `ii_*` entries and the count (SC-003)

## Phase 7: Polish and evidence

- [X] T015 Feature check: Debug and Release builds (/W4 /WX), `ctest --preset windows-msvc-release -R` the feature tests plus catalog and baseline, core-only build and `ctest --preset windows-msvc-core-debug -R "core|catalog"`; save output to `.autonomy/evidence/MG-247/feature-check.log`
- [X] T016 Commit `feat(mg-247): ...` with the evidence (no attribution lines)

## Dependencies

Serial T001 -> T016; T002-T006 before T007-T011; T012 after all strategies; T016 after T015.

## Parallel opportunities

T013 (research docs) is independent of T008-T011.

## Implementation strategy

MVP = piano and divisi (US1), then guitar (US2), breathing (US3), integration and gates (US4).

## Phase 8: Convergence

- [X] T017 Add to `tests/unit/test_instrument_idioms.cpp` a piano case (E major, tonic chord, register 53-65) where no chord tone lies above the root-position bass and assert the hand property holds with a bass whose pitch class is not the root, per US1/AC1 exception (partial)
- [X] T018 Add to `tests/unit/test_instrument_idioms.cpp` an assertion that `ii_brass_call_response` fails with `idiom.infeasible` on a context whose bars differ in length, per Spec Edge Cases (partial)
