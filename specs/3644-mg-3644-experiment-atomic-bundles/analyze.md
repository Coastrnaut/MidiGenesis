# Analysis: MG-3644 (2026-12-17)

| ID | Category | Severity | Location | Summary | Resolution |
|---|---|---|---|---|---|
| I1 | Inconsistency | MEDIUM | tasks.md T019 | revise.md is owned by the Music session (decision on revise.md lessons); engineering must not edit it | Fixed: T019 reports the change to the lead and notes it in quickstart.md |
| C1 | Coverage | LOW | spec FR-014 | Replay/resume of a split choice had no explicit task | Fixed: T020 names the existing resume and replay cases |
| A1 | Ambiguity | LOW | spec Background item 2 | The title-148 mechanism is described from Music's report; the private chart is not available | Accepted: research.md records the finding and the synthetic regression case |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001, FR-002 | T017, T018 |
| FR-003, FR-004 | T003 (final-state check in replace), T015, T016 |
| FR-005 | T003, T004 (atomic out), T016 |
| FR-006 | T003, T004, T005 |
| FR-007, FR-008 | T006, T007, T008, T010 |
| FR-009 | T009, T010 |
| FR-010, FR-011 | T011, T012, T014 |
| FR-012 | T011, T012, T013, T017, T006 |
| FR-013, FR-014 | T005, T016, T020 |
| FR-015 | T003 |
| SC-001..SC-006 | T018, T016, T014, T010, T005, T020 |

Constitution: no conflict (Qt-free writer, C++ logic, Python in the experiment exception, offline, stable ordering).

Metrics: 15 FRs, 20 tasks, coverage 100%, 0 critical, 0 high, 1 medium (fixed), 2 low.
