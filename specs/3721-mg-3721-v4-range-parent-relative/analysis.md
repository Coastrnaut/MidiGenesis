# Specification Analysis Report: MG-3721

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | LOW | spec FR-009, tasks T004 | Code and schema id unchanged has no task of its own; T004 keeps the existing row name. | Assert `chart.gate.range` code in T006. |
| C2 | Coverage | LOW | spec SC-003, tasks T008 | SC-003 (no C0 refused by range) is shown only in the combined §9 rerun. | Keep; report it in s9-remedy. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|---|---|---|
| FR-001 | yes | T002, T003, T004 |
| FR-002 | yes | T004, T006 |
| FR-003 | yes | T004, T006 |
| FR-004 | yes | T004, T006 |
| FR-005 | yes | T004, T006 |
| FR-006 | yes | T005, T007 |
| FR-007 | yes | T007 |
| FR-008 | yes | T006 |
| FR-009 | yes | T004 (C1) |
| SC-001 | yes | T006, T009 |
| SC-002 | yes | T007, T008 |
| SC-003 | yes | T008 |

Constitution alignment: no issues (Qt-free core, deterministic, no I/O). Unmapped tasks: none (T001 and T009 are setup and
verification).

Metrics: 9 FR + 3 SC; 9 tasks; coverage 100%; ambiguities 0; duplications 0; critical 0, high 0, medium 0, low 2.

Next action: proceed to implement; C1 folded into T006.
