# Specification Analysis Report: MG-2787

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | tasks T006, T008, T010 | Fix tasks depend on what the scans find; the files are not known before the scans run. | Name every fix and file in the task text when found; keep the scan counts in the test output. |
| C1 | Coverage | LOW | spec Assumptions | Painted widgets other than the piano roll are not measured. | Record as a follow-up open point in the report. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | yes | T003, T004 |
| FR-002 | yes | T005, T006 |
| FR-003 | yes | T002, T007, T008 |
| FR-004 | yes | T006, T008, T010, T012 |
| FR-005 | yes | T009, T010 |
| FR-006 | yes | T004, T005, T007, T009 |
| FR-007 | yes | T012 |
| SC-001..SC-005 | yes | T004, T005, T007, T009, T012 |

**Constitution Alignment Issues**: none (rules Qt-free in mg_core; no tool result claimed; offline).
**Unmapped Tasks**: none (T001 and T011 are setup and registration).

**Metrics**: 7 FR, 5 SC, 12 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.

**Next Actions**: proceed to `/speckit-implement`.
