---
description: "Task list for MG-2383 bounded oracle coverage and distinct Markov sets"
---

# Tasks: MG-2383 bounded oracle coverage and distinct Markov sets

**Input**: `specs/2383-mg-2383-extends-mg-222-constrained-melody-search/` (plan, spec, research, data model, contract)

**Tests**: requested (backlog.r8_110.ac01, SC-002 planted faults).

## Phase 1: Setup

- [X] T001 Register `mg_test_program(mg_core_tests mg2383_search_oracle_check core_standalone/mg2383_search_oracle_check.cpp)` linked to mg_core and add test backlog.r8_110.ac01 (`mg_core_tests mg2383_search_oracle_check ac01`, PASS_REGULAR_EXPRESSION `mg2383_search_oracle_check ac01: OK`, TIMEOUT 600) in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare boundedOracleSpace, oracleSatisfies and oracleSolve in include/midigenesis/generators/melody_search.h and MarkovSetReport and markovSetDistinctness (default window 8, "W < 2 -> markov.bad_window") in include/midigenesis/generators/generators.h per contracts/oracle-and-distinctness.md

## Phase 3: User Story 1 - oracle over a stated space (P1)

**Independent Test**: ac01 part A: the space has 2,064 problems, at least 10% feasible and 10% infeasible; feasible() equals the oracle on every problem; the six solvers return an oracle-accepted line exactly when feasible, else search.infeasible.

- [X] T003 [US1] Implement boundedOracleSpace (1-3 cells of 480 ticks at k*480, velocity 85, pitch sets {60} {63} {60,62} {61,65} {60,64,66} {}, leap 0/1/2/4, repeats true/false, in data-model order) and the exhaustive oracleSatisfies/oracleSolve (no MG-222 calls) in src/generators/melody_search.cpp
- [X] T004 [US1] Write part A of tests/core_standalone/mg2383_search_oracle_check.cpp: size and balance, feasible() vs oracle, and each solver (solveMinCost noise 0, solveForwardChecking leapThreshold 128 maxRepeats 8, solveBidirectional, solveBeam 64, sampleUniform, solveIntervalBudget {0} 0..256) with a fresh RandomStream seed 1; print the counts and the elapsed seconds (SC-004 under 10 s)

## Phase 4: User Story 2 - distinct Markov sets (P1)

**Independent Test**: ac01 part B: planted shared, copied and walk-held pairs are each listed; a disjoint set is clean and reproducible; window 1 is refused.

- [X] T005 [US2] Implement markovSetDistinctness in src/generators/melody.cpp (interval lists; sequences of fewer than 2 pitches never matched; earliest copy window per walk/corpus pair; lists ordered by first then second index)
- [X] T006 [US2] Write part B of tests/core_standalone/mg2383_search_oracle_check.cpp: planted overlap (transposed by +2), planted copy window, walk equal to an expectation sequence, empty sets, window 1 refused, and walks from trainMarkov/sampleMarkov with seed 7 against a disjoint expectation set: clean and identical on a second run

## Phase 5: Polish

- [X] T007 Build mg_core_tests and run backlog.r8_110.ac01, test_melody_search and backlog.r8_014.* (byte-identity of existing outputs: no existing function edited)
- [X] T008 Plants (SC-002): feasible() answering one problem wrong, a solver returning a line on an infeasible problem, and the report ignoring the expectation set each make ac01 fail; restore after each
- [ ] T009 Run governance.interface_index and governance.r6_test_honesty; remove specs/2383-mg-2383-extends-mg-222-constrained-melody-search/RESUME.md in the last commit

## Dependencies

T001, T002 -> US1 (T003 -> T004) and US2 (T005 -> T006) -> Polish. US1 and US2 touch different sources but share the test file, so they run in order.

## Parallel Example

T003 (melody_search.cpp) and T005 (melody.cpp) can be written in parallel.

## Implementation Strategy

MVP: US1. Then US2, then Polish.
