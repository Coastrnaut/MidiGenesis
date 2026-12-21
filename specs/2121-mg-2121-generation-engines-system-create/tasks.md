# Tasks: Documented tie-break for equal-cost melody routes (MG-2121)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/tie-break.md](contracts/tie-break.md)

## Phase 1: Setup

- [X] T001 Register the check: `mg_test_program(mg_core_tests tie_break_route_check core_standalone/tie_break_route_check.cpp)` and CTest `backlog.cap_0504.ac01_documented_tie_break_route` (pass text `tie_break_route_check: OK`, timeout 300) in tests/generators/CMakeLists.txt
- [X] T002 [P] Add the dropped-list row for `backlog.cap_0504.ac01_documented_tie_break_route` (sorted) in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [X] T003 State the tie-break rule (lowest equal-cost line compared cell by cell; values, not list order; noise 0 draws nothing) beside `solveMinCost` in include/midigenesis/generators/melody_search.h

## Phase 3: User Story 1 - Equal routes resolve by a stated rule (P1)

**Independent test**: planted ties in ascending, descending and shuffled candidate order give the rule's route.

- [X] T004 [US1] In `solveMinCost` keep the lower next pitch on an exactly equal continuation cost and the lower first pitch on an equal start cost, in src/generators/melody_search.cpp
- [X] T005 [US1] Planted tie steps (C4 | {Bb3, D4} | C4 both orders; a longer problem with several equal lines, three listing orders, compared with a brute-force lowest equal-cost line) in tests/core_standalone/tie_break_route_check.cpp

## Phase 4: User Story 2 - Anchored melodies can take the exact route (P1)

**Independent test**: exact anchored route identical across seeds; the planted pitch moves (up to D5, down to A3) and time move change non-anchor notes, and the F4 move keeps them (documented limit); all anchors kept; default output equals an explicit 0.5.

- [X] T006 [US2] Add the trailing `double noise = 0.5` argument to `anchoredMelody` (header comment and definition, both passes use it; clamped 0..4 by the solver) in include/midigenesis/generators/melody_search.h and src/generators/melody_search.cpp
- [X] T007 [US2] Anchored steps (two seeds equal at noise 0; result equals the rule's route through the same cells; pitch moves up to D5 and down to A3 and the time move change the phrase, the F4 move keeps the joining notes, and every anchor is kept; default equals explicit 0.5 for the same seed) in tests/core_standalone/tie_break_route_check.cpp

## Phase 5: Polish

- [X] T008 Build `mg_core_tests` and run `backlog.cap_0504.ac01_documented_tie_break_route`, the anchor check `backlog.cap_0180.ac03_melody_keeps_anchor_notes` and the melody search tests (byte identity)
- [X] T009 Interface index and test-honesty governance checks (`governance.interface_index`, `governance.r6_test_honesty`)

## Dependencies

T001-T003 before US1; US1 (T004) before US2 checks (T007 compares with the rule). T002 parallel with T001.

## Implementation strategy

MVP = US1 (the documented rule); US2 adds the exact anchored route in the same check program.
