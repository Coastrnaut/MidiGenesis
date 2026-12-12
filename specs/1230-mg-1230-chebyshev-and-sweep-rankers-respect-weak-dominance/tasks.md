# Tasks: Chebyshev and sweep rankers respect weak dominance (MG-1230)

**Input**: Design documents from `specs/1230-mg-1230-chebyshev-and-sweep-rankers-respect-weak-dominance/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/ranker-dominance.md

**Tests**: requested by the spec (every AC names `core.r8_rank_weak_dominance` with a planted failure).

## Phase 1: Setup

- [ ] T001 Register the Qt-free check `core.r8_rank_weak_dominance` (pass regex `r8_rank_weak_dominance_check: OK`) in tests/core/CMakeLists.txt beside the MG-647 checks, source tests/core_standalone/r8_rank_weak_dominance_check.cpp

## Phase 2: Foundational

- [ ] T002 Add the dominance pass over exact-score tie groups to the per-vector order `chebyshevOrder` in src/analysis/ranking.cpp: after the existing sort, for each maximal run with equal present scores, repeatedly emit the first remaining member (old order) that no remaining member dominates (`objectiveDominates` on the policy-resolved `values`, selection's unknown policy); groups with no dominance pair keep the old order
- [ ] T003 State the dominance tie-break in the ranker comments of include/midigenesis/analysis/ranking.h (RankerKind description) per contracts/ranker-dominance.md

## Phase 3: User Story 1 - Chebyshev ranker puts a dominating candidate first (P1)

**Goal**: A=(0.5,0.9) ranks ahead of B=(0.5,0.5) under `--ranker chebyshev`.
**Independent test**: `core.r8_rank_weak_dominance` case `chebyshev`.

- [ ] T004 [US1] In tests/core_standalone/r8_rank_weak_dominance_check.cpp build the pool (ids "A","B", two "more" objectives, equal weights), assert scores 0.25 and order A, B; planted failure: re-sort the same report with the old comparator (score, resolved count, id) and assert it gives B first (detected)

## Phase 4: User Story 2 - Weight sweep agrees with dominance (P1)

**Goal**: A ahead of B in all 5 vectors of the steps-4 grid; B 0 wins; sweep order starts with A.
**Independent test**: `core.r8_rank_weak_dominance` case `sweep`.

- [ ] T005 [US2] In the same check, for every vector of `simplexWeightGrid(2, 4)` rank the pool with `selectCandidates` (Chebyshev, weights = vector, zero weights allowed where at least one is > 0) and assert A before B; assert the sweep report has 5 vectors, B.sweepWins == 0 and order[0] == A; planted failure: old comparator on vector (1, 0) puts B first (detected)

## Phase 5: User Story 3 - Pools without dominance keep their order (P2)

**Goal**: C=(0.7,0.5), D=(0.5,0.9) keep the order C, D.
**Independent test**: `core.r8_rank_weak_dominance` case `no_dominance`; regression `core.r6_chebyshev`, `core.r6_unknown_policy`, `core.r6_objective_conflict`.

- [ ] T006 [US3] In the same check assert Chebyshev order C, D and sweep order unchanged versus the old per-vector comparator for this pool; planted failure: an augmented score (score + 10 x sum of weighted shortfalls) orders D first (detected); also a three-member chain A > B > E tie case orders A, B, E
- [ ] T007 [US3] Run `core.r6_chebyshev`, `core.r6_unknown_policy`, `core.r6_objective_conflict` and the ranking tests unchanged

## Phase 6: Polish

- [ ] T008 Build Release (agent-ninja-release, build token) and run `core.r8_rank_weak_dominance` plus the MG-647 regression checks; record results in specs/1230-mg-1230-chebyshev-and-sweep-rankers-respect-weak-dominance/evidence.md

## Dependencies

T001 -> T002 -> T003; T004..T006 need T002 (same check file, sequential); T007, T008 last.
US1 and US2 share the T002 change; US3 is the regression guard.

## Parallel opportunities

T003 [doc comment] can be written beside T004..T006; everything else touches one source and one check file, so it runs sequentially.

## Implementation strategy

MVP = US1 (the Chebyshev fix); US2 follows from the same order; US3 proves no regression.
