# Tasks: Refinement trace and rule contracts (MG-2312)

**Input**: spec.md, plan.md, data-model.md, contracts/refinement-trace.md
**Tests**: requested (`backlog.r8_039.ac01`, `backlog.r8_039.ac02`).

## Phase 1: Setup

- [X] T001 Record in specs/2312-mg-2312-extends-mg-091-refinement-orchestration/research.md the lines of src/evolution/evolution.cpp where the first batch is scored, children are scored and the best is replaced

## Phase 2: Foundational

- [X] T002 Add `NoteDelta`, `noteDelta`, `RefinementTraceEntry`, `Counterexample`, `RuleContract`, `EvolutionConfig::rules` (empty) and the report fields (`trace`, `verified`, `repaired`, `rejected`, `bestPassesRules = true`) to include/midigenesis/evolution/evolution.h

## Phase 3: User Story 1 - trace (P1)

- [X] T003 [US1] Implement `noteDelta` (by stable id; per-track counts in track-name order) and write a trace entry where a generation replaces the best in src/evolution/evolution.cpp

## Phase 4: User Story 2 - rules (P1)

- [X] T004 [US2] Implement verify/repair once/re-verify for the first batch (after `generateBatch`, rescoring repaired songs) and for each child before scoring; rejected songs get the lowest score, lineage "rejected by rule <id>" and the log line "<id> rejected: rule <rule>: bar N, track T, note K: <what>"; repaired songs get "repaired by rule <id>"; set `bestPassesRules`
- [X] T005 [US2] Guard every rule code path by `!cfg.rules.empty()` so runs without rules are unchanged

## Phase 5: Tests and polish

- [X] T006 Write tests/core_standalone/refinement_trace_check.cpp: mode `trace` (independent diff of consecutive bests per entry; same best id, scores and stop reason as a run whose trace is ignored; flat score gives an empty trace; planted delta against the first song caught); mode `rules` (repairable "no note above C6" and unrepairable rule; recount of verified, repaired and rejected; no rejected song is best while a passing one exists; no-rules run equals MG-091 lineage log; planted run that ignores rules caught)
- [X] T007 Register `backlog.r8_039.ac01` (trace) and `backlog.r8_039.ac02` (rules) in tests/core/CMakeLists.txt, dropped rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T008 Build mg_core_tests (and test_evolution); run `^backlog\.r8_039\.ac0[12]$|^test_evolution$|^governance\.(r6_test_honesty|gate_core_step_dropped_list)$`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008.

## Phase 6: Convergence

- [X] T009 Keep the run going when every song of a generation is rejected and no elite is kept (SelectionConfig elites 0): select() never picks a song at kRejectedScore past the elites, so `keep` and `next` are empty and rng.below(0) is called (src/evolution/evolution.cpp, the child loop); fall back to the rejected songs by score so the run continues and the report says the best does not pass, and add that case (elites 0, a never-passing rule) to tests/core_standalone/refinement_trace_check.cpp mode rules per US2/AC5, FR-006 (partial)
