# Tasks: MG-274 Multiobjective ranking

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `ObjectiveSense`, `Objective`, `UnknownPolicy`, `RankCandidate`, `RankingOptions`, `RankedCandidate`, `RankingResult` and the functions of contracts/ranking-api.md in include/midigenesis/analysis/ranking.h (FR-001..FR-005)

## Phase 2: Foundational

- [X] T002 Add `metric_tool rank-synthetic` (both policies over `syntheticRankingCandidates()`, JSON per contracts/ranking-api.md) in tests/tools/metric_tool.cpp (FR-007)
- [X] T003 [P] Write tests/oracles/ranking_oracle.py (stdlib): brute-force dominance per policy from the printed values, fronts by definition (front 0 = not dominated; front k+1 = not dominated by any candidate outside fronts <= k), compare with the printed fronts; print "<n> candidates x 2 policies, 0 mismatches"; register CTest `oracle.multiobjective_ranking` in tests/CMakeLists.txt (FR-007, SC-001)

## Phase 3: User Story 1 - Pareto front (P1)

**Independent test**: hand-built fixture fronts; brute-force oracle on the synthetic set.

- [X] T004 [US1] Write failing tests `objectiveScale` (more v, less 1 - v, target fit inside/outside, unknown and missing -> nullopt), `dominanceDefinition` (strict condition; equal vectors do not dominate), `handBuiltFronts` (6 candidates with known fronts {A,B,C}, {D,E}, {F}), `bruteForceFrontsSynthetic` (240 candidates, both policies, every front member undominated by remaining candidates and each candidate of front k+1 dominated by one in front k), `deterministic` in tests/unit/test_ranking.cpp (FR-001, FR-009, SC-001)

## Phase 4: User Story 2 - Unknown metric handling (P1)

- [X] T005 [US2] Write failing tests `unknownIncomparable` (candidate with one unknown objective: dominatedBy 0, dominates nobody, listed in unknownObjectives), `unknownPessimistic` (unknown below every known value; policy name in result), `missingMetricIsUnknown`, `unregisteredMetricRefused` ("ranking.unknown_metric"), `noObjectivesRefused` ("ranking.no_objectives") in tests/unit/test_ranking.cpp (FR-002, FR-006, SC-003)

## Phase 5: User Story 3 - Preference-aware score (P1)

- [X] T006 [US3] Write failing tests `preferenceScore` (weighted mean of known values; known-weight share), `weightsNeverOverrideDominance` (for several weight vectors, no candidate ranked above one dominating it, on the synthetic set), `orderingTieBreaks` (front, score, crowding, id), `crowdingBoundaryInfinite`, `badOptionsRefused` ("ranking.bad_options" for negative / NaN weight, band low > high or outside 0..1, duplicate objective, duplicate candidate id, archive size 0, negative minimum distance), `calibrationObjectives` (objectivesFromCalibration returns Target objectives with the MG-273 bands of sufficient targets only) in tests/unit/test_ranking.cpp (FR-003, FR-005, FR-006, SC-002)

## Phase 6: User Story 4 - Diversity archive (P2)

- [X] T007 [US4] Write failing tests `archiveSizeAndDistance` (size limit; pairwise RMS distance >= minimum; rank order), `archiveSkipsDuplicates` (identical vectors -> one archived), `archiveSkipsAllUnknown`, `emptyAndSingle` in tests/unit/test_ranking.cpp (FR-004, SC-004)
- [X] T008 Record the failing build to .autonomy/evidence/MG-274/red-phase-build.log
- [X] T009 Implement src/analysis/ranking.cpp per spec Clarifications (scale, dominance, repeated non-dominated sorting, crowding, preference score, ordering, archive, synthetic generator with a fixed-seed integer LCG, JSON, error codes)

## Phase 7: Polish

- [X] T010 [P] Add docs/metrics/ranking.md and a pointer section in docs/metrics/round2-families.md
- [X] T011 [P] Record S111 Deb et al. 2002 in docs/research/sources.json, source-register.md (MG-274 row) and round2-musical-intelligence.md; run `python -I scripts/research_check.py`
- [X] T012 Run native gates (Debug, Release, core-only) incl. oracle.multiobjective_ranking and existing suites; save logs under .autonomy/evidence/MG-274/ (SC-005)
- [X] T013 Commit `feat(mg-274): ...` without attribution trailers

## Dependencies

T001 -> T002 -> tests T004..T007 (T003 parallel) -> T008 -> T009 -> T010/T011 -> T012 -> T013.

## Parallel opportunities

T003 with T004..T007; T010 with T011.

## Implementation strategy

MVP = US1 fronts; then unknown handling; then preference score; then archive.

## Phase 8: Convergence

- [X] T014 Align specs/274-mg-274-multiobjective-ranking/contracts/ranking-api.md with the header: `rankingJson(const RankingResult&, const RankingOptions&)` (objectives exported) and `syntheticRankingObjectives()` per plan: contracts (partial)

## Follow-up: in-front order stated (research mismatch item 6, 2026-12-03)

Defect fix after the gate; spec.md and plan.md are unchanged (the Clarifications order already matches the code).

- [X] T015 State the order precisely: `kRankingOrder` header constant (score first inside a front, crowding only as the tie-break, archive separate and never reordering) emitted as "order" by `rankingJson`; test `test_ranking::orderInsideFrontScoreFirst`; docs/metrics/ranking.md order, archive and "Scale in the product" (evolve.rank <= 16 candidates, evolve.search population <= 16, evaluations <= 64)
