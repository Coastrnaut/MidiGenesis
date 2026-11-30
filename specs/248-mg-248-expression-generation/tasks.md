# Tasks: MG-248 Expression generation

**Input**: `specs/248-mg-248-expression-generation/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-248`) and create `specs/248-mg-248-expression-generation/`

## Phase 2: Foundational (tests first)

- [X] T002 Write map and weight oracles in `tests/unit/test_expression_generation.cpp`: ritardando "x / 2 + x^2 / 2" (w(0) = 0, w(1/2) = 3/8, w(1) = 1), rubato w_r(1/2) = (1 + r) / 2 and w_r(1) = 1 for r {0.1, 0.2, 0.3}, metric weights 3 / 2 / 1 / 0 in 4/4, 3/4, 6/8 (FR-001)
- [X] T003 Add contexts (fixture 4/4, E major 3/4, D minor 6/8, 60-72, G major without harmony), lifecycle and global-duration checks against the base line reproduced from `RandomStream(seed).substream(id)`, and independent rule checkers for the six strategies over 5 seeds x 5 contexts with >= 2 distinct outputs (FR-002..FR-008, SC-001) in `tests/unit/test_expression_generation.cpp`
- [X] T004 Add the property matrix (base from the comparator's own substream) vs the other five and `gv_accent_redistribution`, `gv_push_pull`, `gv_swing_curve`, `ne_delayed_climax`, `contour_arch`, `riser_build` (FR-010, SC-002) in `tests/unit/test_expression_generation.cpp`
- [X] T005 Add registry contracts (category `expression`, role Lead, version 1), typed errors (span 11, 1/4 meter, > 8192 steps, unknown id) (FR-009), locked chords read only and baseline (FR-011) in `tests/unit/test_expression_generation.cpp`
- [X] T006 Build and record the failing build in `.autonomy/evidence/MG-248/red-phase-build.log` (exit code included)
- [X] T007 Declare `baseLine`, maps, `metricWeight` and entry points in `include/midigenesis/generators/expression_generation.h` per contracts/expression-generation-api.md

## Phase 3: User Story 1 - Dynamics (P1)

- [X] T008 [US1] Implement validation ("span >= 12", ">= 2 beats per bar", "<= 8192 half-beat steps"), `baseLine` (velocity 80, notes of 1 or 2 half beats truncated at bar ends, walk +-2 ranks reflected), `metricWeight`, `ex_phrase_crescendo` ("56 + round(48 (t - ps) / (pe - ps))", two-bar phrases) and `ex_accent_shaping` ("60 + 12 w + 12 peak") in `src/generators/expression_generation.cpp` (FR-001, FR-002, FR-005, FR-008, FR-009)

## Phase 4: User Story 2 - Timing (P1)

- [X] T009 [US2] Implement `ritardandoMap`, `rubatoMap`, per-bar retiming with legato re-ending, `ex_cadence_ritardando` (bars b mod 4 = 3 and the last), `ex_rubato_compensation` (r per bar from {0.1, 0.2, 0.3}) and `ex_ensemble_timing` (second voice velocity 64, shared +-beat / 16 deviations on non-bar-line beats) in `src/generators/expression_generation.cpp` (FR-003, FR-006, FR-007)

## Phase 5: User Story 3 - Articulation (P1)

- [X] T010 [US3] Implement `ex_articulation_contrast` (bar legato when bars - 1 - b is even: duration slot, Legato; else slot / 2, Staccato) in `src/generators/expression_generation.cpp` (FR-004)

## Phase 6: User Story 4 - Failures, provenance, history (P1)

- [X] T011 [US4] Register the six strategies and append `ex::registerExpressionStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `277 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, `README.md` (FR-011)
- [X] T012 [US4] Add the MG-248 entry (existing S026, S027) to `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py` (FR-011)
- [X] T013 [US4] Verify the `docs/catalog/fixtures.json` diff only adds `ex_*` entries and the count (SC-003)

## Phase 7: Polish and evidence

- [X] T014 Feature check: Debug and Release builds (/W4 /WX), `ctest --preset windows-msvc-release -R` the feature tests plus catalog and baseline, core-only build and `ctest --preset windows-msvc-core-debug -R "core|catalog"`; save output to `.autonomy/evidence/MG-248/feature-check.log`
- [X] T015 Commit `feat(mg-248): ...` with the evidence (no attribution lines)

## Dependencies

Serial T001 -> T015; T002-T006 before T007-T010; T011 after all strategies; T015 after T014.

## Parallel opportunities

T012 (research docs) is independent of T008-T010.

## Implementation strategy

MVP = base line and dynamics (US1), then timing (US2), articulation (US3), integration and gates (US4).

## Phase 8: Convergence

- [X] T016 Assert in `tests/unit/test_expression_generation.cpp` that on equal half-beat slots of every context bar the rounded ritardando gaps are non-decreasing and the rubato gaps of the first half exceed those of the second half while the mapped bar end equals the bar length, per US2/AC1 and US2/AC2 (partial)
