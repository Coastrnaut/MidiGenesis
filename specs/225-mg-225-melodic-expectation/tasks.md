# Tasks: MG-225 Melodic expectation

**Input**: `specs/225-mg-225-melodic-expectation/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-225`)

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_melodic_expectation.cpp`: hand-computed reference scores, bounds/transposition invariance/proximity monotonicity on 1,000 random contexts (SC-001); 5 variants x 5 seeds x 5 contexts validity, determinism, seed variety and tonic close (FR-007, SC-002); per-variant signature properties (FR-002..FR-006) and the 8-strategy matrix including `beam_search_melody`, `contour_arch`, `markov_order1` (SC-003); `expect.infeasible` on a register without tonic; registry contracts; baseline fingerprints (SC-005)
- [X] T003 Record the failing build in `.autonomy/evidence/MG-225/red-phase-build.log`

## Phase 3: User Story 1 - Expectancy score (P1)

- [X] T004 [US1] Declare `ExpectancyBreakdown` (components 0..1, total = 0.4 P + 0.25 RD + 0.2 ID + 0.15 RR), `breakdown`, `expectancy`, `lineExpectancy`, thresholds (0.35, 0.6, 6 semitones) in `include/midigenesis/generators/melodic_expectation.h`
- [X] T005 [US1] Implement the score in `src/generators/melodic_expectation.cpp`

## Phase 4: User Story 2 - Five variants (P1)

- [X] T006 [US2] Implement the shared step-wise generator (seeded rhythm grid, scale candidates within 12 semitones, chord-tone soft weight, stepwise tonic close) and the five variant rule sets in `src/generators/melodic_expectation.cpp`
- [X] T007 [US2] Register the five strategies and append the call in `src/generators/catalog.cpp`; regenerate `docs/catalog/fixtures.json` and `docs/catalog/strategies.md`; update `cli.catalog` to `150 strategies` in `tests/CMakeLists.txt`

## Phase 5: User Story 3 - Independent review (P2)

- [X] T008 [US3] Run an independent reviewer agent over `src/generators/melodic_expectation.cpp`, its header and `tests/unit/test_melodic_expectation.cpp`; store the report and the disposition of each finding in `.autonomy/evidence/MG-225/independent-review.md`

## Phase 6: Polish

- [X] T009 Debug/Release/core builds and CTest with logs in `.autonomy/evidence/MG-225/`
- [X] T010 Commit `feat(mg-225): ...`

## Dependencies

Serial T001 -> T010 (T008 after T006/T007 so the reviewer sees the final code).

## Implementation strategy

MVP = US1 score (fully hand-checkable), then the variants, then the review.

## Phase 7: Convergence

- [X] T011 CRITICAL: escalate the stale studio assertion `engineCount() == 118` (tests/gui/test_studio.cpp:316, outside write scope; actual 150) in `.autonomy/evidence/MG-225/notes.txt` and the final report per Constitution V (contradicts)
- [X] T012 Document `kRealizationMean` (0.77), the no-three-repeats rule, close reachability (steps <= 4 semitones) and the post-generation verify rule in `specs/225-mg-225-melodic-expectation/data-model.md` per FR-002/FR-007 (partial)
