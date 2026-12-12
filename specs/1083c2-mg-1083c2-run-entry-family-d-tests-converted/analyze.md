# Analysis: MG-1083c2 (2026-12-10, before implement)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| F1 | Inconsistency | MEDIUM | plan.md Registration, tasks T011 | research.r7_runner_context is registered in tests/r6/experiments.cmake but the program is declared in tests/evidence/CMakeLists.txt; mg_core_tests is one runner, so a case is reachable from any add_test once the source is part of it, but the declaration must be configured before use only for the governance text check | T011 confirms the configure order; if the declaration is not seen, move it to a block both see |
| F2 | Coverage | LOW | spec FR-008 | protective rule with no task | constraint on every task; checked at T016 (git diff names no protected path) |
| F3 | Underspecification | LOW | tasks T013 | the mutant list is left to implement | name mutants per assertion group (outcome line, exit, written byte, equiv, attribute name, wording rule, reason) in the runner header |

Coverage: FR-001 T006 T009 T011; FR-002 T004 T007 T010; FR-003 T005 T008 T011; FR-004 T012 T013; FR-005 T005 T008;
FR-006 T002 T003; FR-007 T015; FR-008 all (F2). SC-001 T016; SC-002 maps; SC-003 T013; SC-004 T015 T016.

Metrics: 8 FR, 4 SC, 16 tasks, coverage 100%, 0 ambiguities, 0 duplicates, 0 critical. Constitution: no conflict.
Next: implement.
