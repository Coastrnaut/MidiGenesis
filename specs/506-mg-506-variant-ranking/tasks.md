# Tasks: MG-506 Variant ranking

**Input**: spec.md, plan.md, data-model.md, contracts/variant-ranking.md, research.md, quickstart.md
**Tests**: required (constitution V; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Register `core.variant_ranking` in `tests/candidate_feedback.cmake`
- [X] T002 [P] Register source S894 (Carbonell & Goldstein 1998, section 2) in `docs/research/*` and `docs/round3/research/research-review.md`; write `docs/round3/research/mg-506-variant-ranking.md`

## Phase 2: Foundational (tests first)

- [X] T003 Declare the contract in `include/midigenesis/orchestration/variant_ranking.h` with stubs in `src/orchestration/variant_ranking.cpp`
- [X] T004 Write `tests/core_standalone/variant_ranking_check.cpp` and `tests/gui/test_variant_ranking_panel.cpp` (stub panel); record the red phase in `.autonomy/evidence/MG-506/red-phase.log`

## Phase 3: User Story 1 - Order by chosen criteria (P1)

- [X] T005 [US1] Implement validation ("weight > 0", "preference weight >= 0", "diversity 0..1", "0 <= low <= high <= 1"), candidate loading, metric criterion values (`objectiveValue`), relevance and the plain order with explanations in `src/orchestration/variant_ranking.cpp`

## Phase 4: User Story 2 - Unknowns visible (P1)

- [X] T006 [US2] Implement unknown listing, known share of weight, tiers (no known criterion last; "unknown last" option)

## Phase 5: User Story 4 - Reproducible, nothing changes (P1)

- [X] T007 [US4] Implement deterministic tie-breaks, `inputsHash`, `toJson`/`text` and the "approves nothing" note; no write path

## Phase 6: User Story 3 - Choices and variety (P2)

- [X] T008 [US3] Implement the choices criterion (MG-504 summary strength -> 1/(1+e^-s), uncompared unknown, label) and maximal-marginal-relevance diversity with fingerprint similarity and explanation of the penalty
- [X] T009 [US3] Implement the undocked `src/gui/variant_ranking_panel.{h,cpp}` (metric criteria list with sense and weight, choices weight, variety, unknown placement, Rank, ranked list with explanations, inputs fingerprint, status; no approve control; accessible names)

## Phase 7: Polish

- [X] T010 Capability-map rows; `python -I scripts/ux_capability_check.py`; `python -I scripts/research_check.py`
- [X] T011 Native verification (Release build; targeted ctest incl. `core.ranking`, `core.preference` and diversity regressions; core Release build and `core.variant_ranking`); evidence README; scoped commit

## Dependencies

Setup and foundational first; US1 -> US2 -> US4 -> US3 (one source file); panel after the core; polish last.

## Parallel opportunities

T002 parallel with T003/T004. Optional real validation: none.

## Implementation strategy

MVP = US1 + US2 + US4 (honest, reproducible order); then choices, variety and the panel.

## Phase 8: Convergence

- [X] T012 Add a "target band" sense with low/high inputs (0 <= low <= high <= 1) to `src/gui/variant_ranking_panel.{h,cpp}` and cover it in `tests/gui/test_variant_ranking_panel.cpp`, per FR-001 / FR-010 (partial)
