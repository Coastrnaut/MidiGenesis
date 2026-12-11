# Specification Analysis Report: MG-1083c5

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Coverage | MEDIUM | tasks.md T008; spec FR-004 | The run-all new-only cases (missing `outcome`, entry timeout) never run the oracle, so oracle mutants cannot reach them. | Name them in the map as guards of fixed inputs (FR-004 allows this); they still run in both old and new on every tree. |
| F2 | Consistency | LOW | run_all_check.py prints `FAIL:` (colon); contract `FAIL <id>:` | evidence.r7_run_all has no fail regex, so the prefix change is harmless; evidence.r7_cleanroom's regex `FAIL ` matches the new lines. | None. |
| F3 | Coverage | MEDIUM | tasks.md T002 | Moving rewrite() into the shared header touches governance.r6_cleanroom_planted_diff. | T013/T014 run `^governance\.r6_cleanroom_`; keep it. |
| F4 | Underspecification | LOW | spec Edge Cases | The commit-mode reference run goes through the oracle only (as before). | Stated in plan Summary; no change. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | yes | T006, T014 |
| FR-002 | yes | T003, T009 |
| FR-003 | yes | T004, T005 |
| FR-004 | yes | T007, T008 |
| FR-005 | yes | T004, T005 |
| FR-006 | yes | T002, T004, T005 |
| FR-007 | yes | T011, T012, T013 |
| FR-008 | constraint | all |
| SC-001..004 | yes | T014, T009, T008, T013 |

**Constitution Alignment Issues**: none.

**Unmapped Tasks**: none.

**Metrics**: 8 requirements, 4 success criteria, 15 tasks, coverage 100% (FR-008 as a constraint), 0 ambiguities,
0 duplications, 0 critical issues.

**Next Actions**: proceed to /speckit-implement after MG-1083c4; record F1 in the run-all map's Reach section.
