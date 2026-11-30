# Tasks: MG-222 Constrained melody search

**Input**: Design documents from `specs/222-mg-222-constrained-melody-search/`
**Tests**: required (constitution §V; spec US1-US4). Tests are written first and must fail to build before the module exists.

## Phase 1: Setup

- [X] T001 Bind the feature with `python -I scripts/speckit_feature.py MG-222` and confirm `.specify/feature.json` points to `specs/222-mg-222-constrained-melody-search`

## Phase 2: Foundational (tests first, red phase)

- [X] T002 Write `tests/unit/test_melody_search.cpp` (QtTest) covering: brute-force feasibility/optimality oracle over >= 200 small problems (FR-002, FR-009, SC-003); impossible constraints -> `search.infeasible`/`search.invalid`/`search.budget_exhausted` (FR-010); uniform-sampling tolerance (FR-006); seven strategies x 5 seeds rule checks on fixture, E major 3/4, D minor 6/8, narrow range 60-72 (FR-011, SC-002); signature properties hold 5/5 and fail >= 1/5 for `beam_search_melody` (SC-004); seed variety >= 4/5 distinct (SC-005); baseline 118 fingerprints unchanged vs `docs/catalog/fixtures.json` (FR-012, SC-006)
- [X] T003 Build and record the failing (red) build to `.autonomy/evidence/MG-222/red-phase-build.log`

## Phase 3: User Story 3 - Feasibility oracle (P2, prerequisite of the solvers)

- [X] T004 [US3] Declare problem model (`SearchSlot`: start, duration > 0, allowed pitches, stepIn, stepOut, velocity 1..127; `MelodyProblem`: slots, maxLeap >= 0), `satisfies`, `feasible`, `countSolutions` in `include/midigenesis/generators/melody_search.h`
- [X] T005 [US3] Implement validation (`search.invalid` for no slots / non-positive duration / negative leap), backward reachability and solution counting in `src/generators/melody_search.cpp`

## Phase 4: User Story 1 - Rule-satisfying melodies with explicit failure (P1)

- [X] T006 [US1] Implement `solveMinCost` (DP with seeded noise), `solveForwardChecking` (gap-fill + repeat rules, node budget <= 200000), `solveBidirectional`, `solveBeam` (beam <= 64), `sampleUniform`, `solveIntervalBudget` (budget <= 256) and `realize` in `src/generators/melody_search.cpp`
- [X] T007 [P] [US1] Create private helpers (slot grid per meter, strong beats, chord tones with tonic-triad fallback, scale pitches in range, tonic pitch) in `src/generators/strategy_support.h`

## Phase 5: User Story 2 - Seven distinct strategies (P1)

- [X] T008 [US2] Implement `registerConstrainedSearchStrategies` with `search_dp_smooth`, `search_forward_check`, `search_bidirectional_phrase`, `search_cadence_target`, `search_exact_endpoint`, `search_interval_budget`, `search_rhythm_conditioned` (ID, version 1, provenance, parameters with bounds) in `src/generators/melody_search.cpp`
- [X] T009 [US2] Append the registration call at the end of `registerBuiltinStrategies` in `src/generators/catalog.cpp` (baseline order untouched)

## Phase 6: User Story 4 - Baseline preservation (P1)

- [X] T010 [US4] Regenerate `docs/catalog/fixtures.json` and `docs/catalog/strategies.md` with `catalog_tool`; confirm via git diff that only new entries and totals changed
- [X] T011 [US4] Update `cli.catalog` expectation to `125 strategies` in `tests/CMakeLists.txt`

## Phase 7: Polish

- [X] T012 Run Debug/Release/Qt-free core builds and CTest; save logs under `.autonomy/evidence/MG-222/`
- [X] T013 Record the studio GUI count assertion (`tests/gui/test_studio.cpp`, out of write scope) as an integration follow-up in the evidence notes
- [x] T014 Commit `feat(mg-222): ...` with spec artifacts, code, tests, fixtures and evidence
  - Ticked in MG-146 audit (2026-11-30): evidenced by commit a4bb07d feat(mg-222).

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 (T007 parallel) -> T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014.

## Parallel opportunities

T007 can be written alongside T006 (different file). Everything else is serial (shared files, shared build).

## Implementation strategy

MVP = US3 + US1 (oracle + solvers proven by brute force), then US2 strategies, then US4 fixture regeneration.

## Phase 8: Convergence

- [X] T015 CRITICAL: escalate the stale studio assertion `engineCount() == 118` (tests/gui/test_studio.cpp:316, outside write scope) to the integration owner in `.autonomy/evidence/MG-222/notes.txt` and the final report; do not mask the registry count per Constitution V (contradicts)
- [X] T016 Align the gap-fill wording in `specs/222-mg-222-constrained-melody-search/spec.md` FR-003 and `research.md` with the implemented rule (|interval| >= 5 semitones, a fourth or more) per FR-003 (contradicts)
- [X] T017 Document in `tests/unit/strategy_test_support.h` why the narrow register is 60-72 (64-72 holds no D-minor tonic) per T002 (partial)
