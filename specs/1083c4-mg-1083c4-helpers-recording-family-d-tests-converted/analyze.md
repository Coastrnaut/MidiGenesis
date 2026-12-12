# Specification Analysis Report: MG-1083c4

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Underspecification | MEDIUM | tasks.md T008; spec FR-004 | Every runner mutant repeats the E35 equivalence run (two dry runs) on both sides, so a tree costs about two baseline runs; the task does not bound the number of trees. | Keep the runner mutants to the part a/b/c literals (about 6) plus the control; prove part d with the paired mutants of T009. |
| F2 | Consistency | LOW | tasks.md T005, T011; contract | T005 keeps the old full mode beside `--run` for the proof; T011 removes it. The contract describes only the final form. | Acceptable: the contract is the end state; T011 records the reduction. |
| F3 | Coverage | LOW | spec FR-008 | FR-008 (prohibitions) has no task of its own. | It is a constraint on every task; the targeted-test log and the final diff review (T016/T017) show no prohibited path changed. |
| F4 | Terminology | LOW | spec, plan | "residual part" (spec) and "residual" (tasks) name the same reduced file. | None. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs | Notes |
|-------------|-----------|----------|-------|
| FR-001 | yes | T006, T016 | properties kept in the registration |
| FR-002 | yes | T002, T010 | |
| FR-003 | yes | T003, T004 | |
| FR-004 | yes | T007, T008, T009 | |
| FR-005 | yes | T005, T011 | |
| FR-006 | yes | T003 | plant_root.h |
| FR-007 | yes | T012, T013, T014, T015 | |
| FR-008 | constraint | all | F3 |
| FR-009 | yes | T008 | |
| SC-001..004 | yes | T016, T010, T008/T009, T015 | |

**Constitution Alignment Issues**: none (I native toolchain with the residual justified, II offline, V evidence before
removal, VI honest quality, VII provenance).

**Unmapped Tasks**: none (T001 old-run baseline serves FR-004; T017 bookkeeping).

**Metrics**: 9 requirements, 4 success criteria, 17 tasks, coverage 100% (FR-008 as a constraint), 0 ambiguities,
0 duplications, 0 critical issues.

**Next Actions**: proceed to /speckit-implement; apply F1 when writing the mutation runner.
