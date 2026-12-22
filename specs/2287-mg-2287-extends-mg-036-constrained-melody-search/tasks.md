# Tasks: MG-2287 melody conflict set and tied repeat pattern

**Input**: plan.md, spec.md, data-model.md, contracts/melody-conflict.md. Tests requested (backlog.r8_014.*).

## Phase 1: Setup

- [ ] T001 Add `repeatOf` ("entries -1 or 0..k-1; size <= positions"), `tieRepeats` (default false), MelodyConflictReport and explainMelodyConflict to include/midigenesis/generators/generators.h
- [ ] T002 Register backlog.r8_014.ac01..ac03 (mg_core_tests mg2287_melody_conflict_check) in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [ ] T003 Factor the per-position cell data (time, strong beat, chord) and candidate filter of constrainedMelody into helpers in src/generators/melody.cpp, outputs unchanged

## Phase 3: User Story 1 - conflict report (P1)

- [ ] T004 [US1] Implement the exact DFS check (budget 200,000 nodes) and the deletion-order minimal conflict set in src/generators/melody.cpp
- [ ] T005 [P] [US1] Test ac01 (infeasible request named set; loosening each named one makes it satisfiable; each needed; feasible request empty set) in tests/core_standalone/mg2287_melody_conflict_check.cpp

## Phase 4: User Story 2 - tied repeat pattern (P1)

- [ ] T006 [US2] Enforce repeatOf in the beam (skip non-equal candidates only when set), validate entries (search.bad_spec), merge ties after the beam in src/generators/melody.cpp
- [ ] T007 [P] [US2] Test ac02 (bar 2 equals bar 1; tie merges and shortens the note count; no pattern equals MG-036 for the same seed; bad entries refused) in tests/core_standalone/mg2287_melody_conflict_check.cpp

## Phase 5: User Story 3 - refusal text (P2)

- [ ] T008 [US3] Append the conflict set, "a line exists" or "undecided" to the search.infeasible message in src/generators/melody.cpp
- [ ] T009 [P] [US3] Test ac03 (infeasible refusal names the set; beam width 1 losing a line says a line exists) in tests/core_standalone/mg2287_melody_conflict_check.cpp

## Phase 6: Polish

- [ ] T010 Build mg_core_tests and the generator tests; run backlog.r8_014.* and the MG-036 tests; plant each behaviour reverted and see its test fail; restore

## Dependencies

T001, T003 before stories; story implementations before their tests; T010 last.
