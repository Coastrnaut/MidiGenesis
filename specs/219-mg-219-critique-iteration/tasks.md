# Tasks: MG-219 Critique iteration

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/iteration-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/critique_iteration.h per contracts/iteration-api.md: `IterationOptions` (maxRounds "3 (1..8)", margin "0.01 (finite, >= 0)", patience "1 (1..3)", maxProviderCalls "2 (0..8)", maxOutputTokens "2048 (0..16384)", maxMillis "0 (0..600000, 0 = none)", critic, revision "candidatesPerFinding 1..8", provider, model, seed), `IterationMeasure`, `IterationRound`, `IterationStop`, `IterationResult`, `IterationProposal`, `validateIterationOptions`, `iterateCritique`, `findingLoad`, `iterationProposal`, `iterationResultToJson`, `iterationStopName` (FR-001..FR-008)

## Phase 2: User Story 1 - Bounded rounds (P1)

- [X] T002 [US1] Write failing tests in tests/unit/test_orch_iteration.cpp: `boundedRounds` (at most maxRounds; stop reason documented; shared state unchanged), `acceptanceRule` (each accepted round: independently re-critiqued load of the recorded after-project <= before - margin and count not grown; each rejected round leaves the candidate revision unchanged), `stagnation` (margin 1000 -> no accepted round, stop `stagnation` after `patience` rounds), `deterministic`, `noFindings` (threshold 1 -> `no_findings`, zero rounds), `lockedUntouched` (locked LEAD track identical in every recorded project) (FR-001..FR-003, SC-001, SC-002, SC-004)

## Phase 3: User Story 2 - Traceability and rollback (P1)

- [X] T003 [US2] Write failing tests `traceable` (every round records before/after measures, patch finding/track/bars/seed, transaction ops, content revisions, counts, reason) and `rollback` (proposal up to each accepted round, staged and approved on a fresh state, reproduces the recorded revision; round 0, a rejected round and an unknown round -> `orch.iter.bad_round`) in tests/unit/test_orch_iteration.cpp (FR-004, FR-005, SC-003)

## Phase 4: User Story 3 - Budgets and honesty (P2)

- [X] T004 [US3] Write failing tests `providerBudget` (counting mock: requests <= maxProviderCalls; stop `budget` when rounds remain; zero budget -> no request), `cancellation` (cancel before start -> `cancelled`, zero rounds), `honestReport` (basis states measured symbolic deltas; no listening or quality wording in the JSON), `badOptions` in tests/unit/test_orch_iteration.cpp (FR-006..FR-008, SC-001)
- [X] T005 Add an iteration step to tests/core_standalone/orchestration_check.cpp (bounded rounds, shared state unchanged)
- [X] T006 Record the failing build to .autonomy/evidence/MG-219/red-phase-build.log
- [X] T007 Implement src/orchestration/critique_iteration.cpp per spec Clarifications

## Phase 5: Polish

- [X] T008 [P] Write docs/orchestration/critique-iteration.md and the MG-219 note in docs/research/round2-musical-intelligence.md
- [X] T009 Run the native checks and save .autonomy/evidence/MG-219/feature-check.log
- [X] T010 Commit `feat(mg-219): ...` without attribution trailers

## Dependencies

T001 -> T002..T005 -> T006 -> T007 -> T008..T010.

## Parallel opportunities

T008 alongside T009 preparation.

## Implementation strategy

MVP = US1 + US2; then budgets and honesty checks.

## Phase 6: Convergence

- [X] T011 Add test `budgetStopsBeforeNextRound` in tests/unit/test_orch_iteration.cpp (counting mock, maxProviderCalls 1, maxRounds 8, patience 3: the initial critique uses the call, zero rounds run, stop `budget`) per US3/AC1 (partial)
- [X] T012 Align specs/219-mg-219-critique-iteration/data-model.md with the implementation (rollback replays the recorded transactions and verifies the revision by dry run; no private project copies are kept) per data-model (contradicts)
