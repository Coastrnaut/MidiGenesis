# Tasks: MG-249 Transition generation

**Input**: `specs/249-mg-249-transition-generation/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-249`) and create `specs/249-mg-249-transition-generation/`

## Phase 2: Foundational (tests first)

- [X] T002 Write window, arrival, pivot, thinning and ramp oracles by hand in `tests/unit/test_transition_generation.cpp` (ws for W {1, 2, 4} in 4/4, 3/4, 6/8; arrival = tonic triad without a chord at t1; pivot candidates for D minor VII -> i; gaps 1, 1, 2, 2, 4, 4; ramp "60 + floor(60 (j + 1) / M)") (FR-001)
- [X] T003 Add contexts (fixture 4/4, E major 3/4, D minor 6/8, 60-72, G major without harmony) x window_bars {1, 2}, the independent split checker (no note crosses ws, last note ends at t1), the body checker and one window checker per strategy over 5 seeds with >= 2 distinct outputs (FR-002..FR-009, SC-001) in `tests/unit/test_transition_generation.cpp`
- [X] T004 Add the property matrix vs the other six and `riser_build`, `pc_phrase_boundary_fills`, `pc_tom_fill`, `ne_controlled_release`, `rg_alternating_density`, `ot_sparse_to_dense` (FR-011, SC-002) in `tests/unit/test_transition_generation.cpp`
- [X] T005 Add registry contracts (category `transition`, roles, version 1, parameter `window_bars` [1, 4] default 1), typed errors (W = 1.5, W >= bars, span 11, 1/4 meter, > 8192 steps, pickup without room, unknown id) (FR-010), locked chords read only and baseline (FR-012) in `tests/unit/test_transition_generation.cpp`
- [X] T006 Build and record the failing build in `.autonomy/evidence/MG-249/red-phase-build.log` (exit code included)
- [X] T007 Declare window, arrival, pivot helpers and entry points in `include/midigenesis/generators/transition_generation.h` per contracts/transition-generation-api.md

## Phase 3: User Story 1 - Melodic and harmonic transitions (P1)

- [X] T008 [US1] Implement validation ("window_bars integer in [1, 4] and < bars", "span >= 12" for melodic strategies, ">= 2 beats per bar", "<= 8192 half-beat steps"), `windowStart`, `arrivalChord`, `pivotTriads`, the body line, `tr_pivot_bridge`, `tr_motif_pickup` and `tr_register_sweep` in `src/generators/transition_generation.cpp` (FR-001..FR-004, FR-009, FR-010)

## Phase 4: User Story 2 - Rhythmic and energy transitions (P1)

- [X] T009 [US2] Implement `tr_rhythmic_thinning` (gaps 2^floor(j / 2) half beats), `tr_energy_ramp` (quarter beats, "60 + floor(60 (j + 1) / M)", ranks non-decreasing) and `tr_dropout` (lower layer velocity 72 per beat, upper layer velocity 88 only in the body) in `src/generators/transition_generation.cpp` (FR-005, FR-007, FR-008)

## Phase 5: User Story 3 - Drum fill (P1)

- [X] T010 [US3] Implement `tr_drum_fill` (body 42 / 36 / 38 on h, window toms[floor(6 j / M)] on q with velocity "70 + floor(50 j / M)") in `src/generators/transition_generation.cpp` (FR-006)

## Phase 6: User Story 4 - Failures, provenance, history (P1)

- [X] T011 [US4] Register the seven strategies and append `tr::registerTransitionStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `292 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, `README.md` (FR-012)
- [X] T012 [US4] Add the MG-249 entry (existing S060) to `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py` (FR-012)
- [X] T013 [US4] Verify the `docs/catalog/fixtures.json` diff only adds `tr_*` entries and the count (SC-003)

## Phase 7: Polish and evidence

- [X] T014 Feature check: Debug and Release builds (/W4 /WX), `ctest --preset windows-msvc-release -R` the feature tests plus catalog and baseline, core-only build and `ctest --preset windows-msvc-core-debug -R "core|catalog"`; save output to `.autonomy/evidence/MG-249/feature-check.log`
- [X] T015 Commit `feat(mg-249): ...` with the evidence (no attribution lines)

## Dependencies

Serial T001 -> T015; T002-T006 before T007-T010; T011 after all strategies; T015 after T014.

## Parallel opportunities

T012 (research docs) is independent of T008-T010.

## Implementation strategy

MVP = window, body and melodic transitions (US1), then rhythmic and energy (US2), drum fill (US3), integration and gates (US4).

## Phase 8: Convergence

- [X] T016 Assert in `tests/unit/test_transition_generation.cpp` that every `tr_dropout` lower-layer note is a chord tone at its beat whenever the lower half of the register holds one, per Spec Clarifications Q5 (partial)
