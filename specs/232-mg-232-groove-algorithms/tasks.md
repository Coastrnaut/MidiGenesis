# Tasks: MG-232 Groove algorithms

**Input**: `specs/232-mg-232-groove-algorithms/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-232`)

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_groove_algorithms.cpp`: identity at amount 0 for six approaches x 4 contexts (SC-001); bounded timing at amounts 0.25/0.6/1.0 x 5 seeds x 4 contexts with index-aligned comparison (|delta| <= floor(amount x pulse / 3), same pitch and duration, inside the span, no same-layer overlap) and strategy notes == transform output (SC-002, FR-002); reference pattern shape (FR-001); registry contracts (category `groove`, `amount` [0, 1] default 0.6); typed errors (1 bar, register 60-80, amount 1.5 via the interface, unknown id, registry amount 2) (FR-010); read-only locked chords; baseline fingerprints (FR-011)
- [X] T003 Add base-free signature properties (grid offsets, register halves, velocity bands) for the six approaches over 5 seeds x 4 contexts at the default amount, and the matrix against the other approaches, `groove_swing_riff` and `drums_breakbeat` (SC-003) in `tests/unit/test_groove_algorithms.cpp`
- [X] T004 Build and record the failing build in `.autonomy/evidence/MG-232/red-phase-build.log` (exit code included)
- [X] T005 Declare `grooveReference`, `timingBound`, `applyGrooveAlgorithm`, constants and `registerGrooveAlgorithmStrategies` in `include/midigenesis/generators/groove_algorithms.h` per contracts/groove-algorithms-api.md
- [X] T006 Implement the reference pattern, grid helpers, clamping and the amount/identity/bound framework in `src/generators/groove_algorithms.cpp`

## Phase 3: User Story 1 - Feel transformations (P1)

- [X] T007 [US1] Implement `gv_correlated_timing`, `gv_laid_back_bass`, `gv_push_pull` and `gv_swing_curve` in `src/generators/groove_algorithms.cpp` (FR-004..FR-007)

## Phase 4: User Story 2 - Accent and ghost variation (P1)

- [X] T008 [US2] Implement `gv_accent_redistribution` and `gv_ghost_variation` (ghost velocity 32..40, duration pulse / 3, variety redraw and fallback) in `src/generators/groove_algorithms.cpp` (FR-003, FR-008)

## Phase 5: User Story 3 - Errors (P2)

- [X] T009 [US3] Typed errors `groove.infeasible`, `groove.invalid_amount`, `groove.unknown_strategy` in `src/generators/groove_algorithms.cpp` (FR-010)

## Phase 6: Integration and polish

- [X] T010 Append `groovealg::registerGrooveAlgorithmStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `196 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog` with `catalog_tool`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-011)
- [X] T011 Verify the catalog fixture diff is append-only in `docs/catalog/fixtures.json` (SC-004)
- [X] T012 Debug/Release/core gates with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-232/`
- [X] T013 Commit `feat(mg-232): ...` (no attribution lines)

## Dependencies

Serial T001 -> T013; T002-T004 before T005-T009.

## Parallel opportunities

None worth splitting (one module, one test file).

## Implementation strategy

MVP = reference + identity/bound framework + laid-back bass, then the other approaches, then integration and gates.
## Phase 7: Convergence

- [X] T014 Add a test feeding off-grid notes through `gv_swing_curve` (left in place) and checking the bound for arbitrary input in `tests/unit/test_groove_algorithms.cpp` per Spec Edge Cases (partial)
