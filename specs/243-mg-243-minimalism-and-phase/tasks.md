# Tasks: MG-243 Minimalism and phase

**Input**: `specs/243-mg-243-minimalism-and-phase/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-243`) and create `specs/243-mg-243-minimalism-and-phase/`

## Phase 2: Foundational (tests first)

- [X] T002 Write cycle oracles in `tests/unit/test_minimalism_phase.cpp`: phase offset "floor(b / 2) mod N", period 2N and every offset once per cycle (N = 4, 6, 8, 12); `nextPermutation` equals `std::next_permutation` over the 12 permutations of {1, 2, 2, 3} and wraps; cycle lengths 12 and 6; duration parts (sum N, parts 1-3, contain 1 and 2, sorted) for N in {3, 4, 6, 8, 12} x 20 seeds (FR-001, SC-001)
- [X] T003 Add contexts, generic checks (span, register, diatonic, velocity 1-127, no duplicate start/pitch) (FR-007), five process rules reconstructed from the notes per spec US1, 5 x 5 seeds x 5 contexts with >= 2 distinct outputs, matrix vs the other four and `additive_process`, `phasing_process`, `isorhythm`, `rg_additive_grouping`, `motif_rhythm_rotation`, `ax_phase_shift` (FR-002..FR-006, FR-009, SC-002) in `tests/unit/test_minimalism_phase.cpp`
- [X] T004 Add registry contracts (category `minimalism`, role Lead, version 1), typed errors (1 bar, span 11, > 8192 steps, 1/4 metre "N < 3", unknown id) (FR-008), locked chords read only, baseline (FR-010) in `tests/unit/test_minimalism_phase.cpp`
- [X] T005 Build and record the failing build in `.autonomy/evidence/MG-243/red-phase-build.log` (exit code included)
- [X] T006 Declare computations and strategy entry points in `include/midigenesis/generators/minimalism_phase.h` per contracts/minimalism-phase-api.md

## Phase 3: User Story 2 - Bounded cycle computations (P1)

- [X] T007 [US2] Implement `phaseOffset`, `phaseCycleBars`, `nextPermutation`, `permutationCycleLength`, `durationParts`, `accumulationLayers` in `src/generators/minimalism_phase.cpp` (FR-001)

## Phase 4: User Story 1 - Transformations (P1)

- [X] T008 [US1] Implement grid/validation and `mp_additive_process`, `mp_subtractive_process` in `src/generators/minimalism_phase.cpp` (FR-002, FR-003, FR-007, FR-008)
- [X] T009 [US1] Implement `mp_phase_shift`, `mp_rhythmic_permutation`, `mp_register_accumulation` in `src/generators/minimalism_phase.cpp` (FR-004..FR-006)

## Phase 5: User Story 3 - Failures, provenance, history (P1)

- [X] T010 [US3] Append `mph::registerMinimalismPhaseStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `257 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-010)
- [X] T011 [US3] Add the MG-243 entry (existing S021, S058, S059; generic techniques) to `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py` (FR-010)
- [X] T012 [US3] Verify the `docs/catalog/fixtures.json` diff only adds `mp_*` entries and the count (SC-003)

## Phase 6: Polish and evidence

- [X] T013 Commit `feat(mg-243): ...` (no attribution lines)
- [X] T014 Debug/Release/core gates on the clean committed tree with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-243/`

## Dependencies

Serial T001 -> T014; T002-T005 before T006-T009; T010 after all strategies; T014 after T013.

## Parallel opportunities

T011 (research docs) is independent of T007-T009.

## Implementation strategy

MVP = cycle computations with oracles (US2), then transformations (US1), then integration and gates (US3).

## Phase 7: Convergence

- [X] T015 Render `mp_phase_shift` over 2N + 2 bars (4/4 and 3/4) in `tests/unit/test_minimalism_phase.cpp` and assert the phase rule holds and bar 2N equals bar 0 (back in phase at offset 0) per US1/AC3 (partial)
