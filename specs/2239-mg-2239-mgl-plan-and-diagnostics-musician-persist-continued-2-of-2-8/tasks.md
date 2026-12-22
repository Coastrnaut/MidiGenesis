# Tasks: Minimal conflict set for an impossible melody request (MG-2239, AC-1)

**Input**: Design documents from `specs/2239-mg-2239-mgl-plan-and-diagnostics-musician-persist-continued-2-of-2-8/`
**Tests**: requested by AC-1 (`backlog.cap_0598.ac01_minimal_conflict_set`).

## Phase 1: Setup

- [X] T001 Register `melody_conflict_check` (tests/core_standalone/melody_conflict_check.cpp) in mg_core_tests and CTest `backlog.cap_0598.ac01_minimal_conflict_set` (PASS_REGULAR_EXPRESSION "melody_conflict_check: OK", TIMEOUT 300) in tests/generators/CMakeLists.txt; add the sorted row `backlog.cap_0598.ac01_minimal_conflict_set\tsame test, same sources, runs in test-release\tyes` to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [X] T002 Declare in include/midigenesis/generators/generators.h: `bool melodyFeasible(const SearchConstraints&, const Context&)` (exact) and `struct MelodyConflict { enum class Kind { Feasible, BackgroundOnly, Conflict } kind; std::vector<std::string> names; }; MelodyConflict minimalMelodyConflict(const SearchConstraints&, const Context&)`; constraint names and loosest forms "range: 21..108; max_leap: 127; end_pitch_class: any; chord_tones_on_strong_beats: off"
- [X] T003 Implement both after `constrainedMelody` in src/generators/melody.cpp: forward reachability with the beam search's filters (no pruning, no randomness), and QuickXplain over the ordered constraints (research.md); `constrainedMelody` itself unchanged

## Phase 3: User Story 1 - Learn which constraints clash (P1)

- [X] T004 [US1] On `search.infeasible` from `constrainedMelody` in the no-anchor path of `melody.constrained`, append to the refusal text per contracts/melody-constrained-refusal.md, keeping the code, in src/mcp/tools/melody_tools.cpp
- [X] T005 [US1] Check steps: three planted clashes ({range, end_pitch_class}; {max_leap, chord_tones_on_strong_beats}; one more) give the expected sets; minimality and conflict property hold for each; a feasible request gives Feasible; an empty-key range gives BackgroundOnly; the planted every-constraint reporter fails the comparison, in tests/core_standalone/melody_conflict_check.cpp
- [X] T006 [US1] MCP step: `melody.constrained` with a planted clash refuses with `search.infeasible` and "minimal conflict set: " plus the expected names; a feasible request answers exactly as `constrainedMelody` with the same seed, in tests/core_standalone/melody_conflict_check.cpp

## Phase 4: Polish

- [X] T007 Build mg_core_tests; run `backlog.cap_0598.ac01_minimal_conflict_set`, `test_generators`, `test_melody_search` and the MCP melody tests through the test token
- [X] T008 Record AC-3 and AC-4 as the proposed split in the final report (no code)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008.

## Implementation strategy

AC-1 only; it is the MVP and the whole of this build.

## Phase 5: Convergence

- [X] T009 Add a beam-only step to tests/core_standalone/melody_conflict_check.cpp: a request the beam search refuses at beam width 1 while `melodyFeasible` finds a melody gives `MelodyConflict::Kind::Feasible` with no names, per FR-006 (partial)
