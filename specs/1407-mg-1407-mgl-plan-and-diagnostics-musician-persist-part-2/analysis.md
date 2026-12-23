# Specification Analysis Report: MG-1407

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | LOW | plan.md Technical Context; tasks.md T005 | The test program is named `diagnostic_stable_id_name_mg1407_check` in the plan and the source file `diagnostic_stable_id_name_check.cpp` in T005 | Use the plan's program name for the source file too (`diagnostic_stable_id_name_mg1407_check.cpp`) |

**Coverage Summary**

| Requirement | Has task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 stable code | yes | T002, T003, T004 | |
| FR-002 offending name | yes | T003 | per contract table |
| FR-003 no case number or seed | yes | T003, T005 | test asserts |
| FR-004 report compatibility | yes | T004, T006 | fuzz tests re-run |
| FR-005 test with planted fault | yes | T005 | |
| SC-001..003 | yes | T005 | |

Constitution alignment: no issue (Qt-free core, offline, determinism, no renamed or reused code).
Unmapped tasks: T001 (resume file, process), T006 (build and evidence).
Metrics: 5 FR, 3 SC, 6 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.

Next actions: proceed to implement; I1 is resolved by naming the source after the plan.
