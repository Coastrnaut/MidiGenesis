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

## After reader round 3 (2026-12-23)

| ID | Category | Severity | Location | Finding | Fix |
|---|---|---|---|---|---|
| I3 | Inconsistency | HIGH | spec FR-006, question text | one ending for a Yes per send and a Yes per run | fixed: two endings, word for word in FR-006 and the contract; T028 |
| I4 | Inconsistency | HIGH | question text, Edge Cases (W1) | the first draft of the second ending said "the AI actions" without the AI verbs tab, which still asks | fixed: the ending names the tab |
| C3 | Coverage | HIGH | spec Edge Cases | "still imported after an edit" had no rule for songs built from an import | fixed: FR-015, SC-006; T025, T026 |
| A2 | Ambiguity | MEDIUM | spec FR-002 | an empty `source` was the person's own | fixed: only a missing `source` is own; T027 |
| I5 | Inconsistency | MEDIUM | spec W5, FR-012, Assumptions | the gap was named for two ways only | fixed: named for every way, with the chart made by `chart-import`; T029; MG-4320 closes it |
| I6 | Inconsistency | MEDIUM | spec SC-001 | "6 of 6", but W5 cannot refuse | fixed: 5 of 5 |
| I7 | Inconsistency | LOW | spec Clarifications | W5 was said to record a confirmation | fixed: W4 only |
| U1 | Underspecification | MEDIUM | spec FR-012 | no window shows the notice line | kept: MG-4336; the two pages name the gap until then |

Coverage of the changed points: FR-002 T027; FR-006 T028; FR-012 T029; FR-014 T021/T024; FR-015 T025/T026; SC-006 T025; SC-007
T028. Requirements 15, tasks 29, coverage 15/15. Constitution: no conflict. Critical issues: 0.
