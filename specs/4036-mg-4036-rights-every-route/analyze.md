# Analysis: MG-4036 (spec, plan, tasks)

| ID | Category | Severity | Location | Finding | Fix |
|---|---|---|---|---|---|
| I1 | Inconsistency | MEDIUM | spec FR-003, plan W1 row | FR-003 put the MG-3449 per-send confirmation into the chain rule, but W1's chain requests carry no material (declared checked-by) | fixed: FR-003 says the verb transports apply the rule with their per-send confirmation |
| C1 | Coverage | MEDIUM | spec FR-009, tasks T016 | no test for a confirmation-line write failure | fixed: T016 adds the unwritable data folder case |
| I2 | Inconsistency | MEDIUM | quickstart regex | test names differed from tasks.md | fixed: quickstart uses the tasks regex |
| C2 | Coverage | LOW | spec FR-013 | "stored projects replay unchanged" has no new task | kept: nothing is written into projects; the existing replay tests stay in the gate |
| A1 | Ambiguity | LOW | spec Assumptions | per-run lifetime is a default | kept as an assumption (owner may change it) |

Coverage: FR-001 T001/T002/T005; FR-002 T001/T015; FR-003 T001/T003/T015; FR-004 T003/T016; FR-005 T004/T016;
FR-006 T006/T008/T016; FR-007 T009/T010/T017; FR-008 T012/T018; FR-009 T001/T006/T016; FR-010 T006/T008/T009;
FR-011 T013/T014; FR-012 T019; FR-013 existing tests. SC-001..SC-005: T015-T018.
Constitution: no conflict. Critical issues: 0. Requirements 13, tasks 20, coverage 13/13.
