# Analysis: spec, plan and tasks against each other

| ID | Kind | Severity | Where | Finding | What was done |
|---|---|---|---|---|---|
| U1 | Underspecified | HIGH | FR-001 | putting the plan back can fail as well, so "always both or neither" can't be promised | the exception is in FR-001, its message in FR-002, the note stays |
| U2 | Underspecified | MEDIUM | FR-007 | a save to the same project with another plan would have met a foreign note | such a save finishes it first |
| I1 | Inconsistent | MEDIUM | Key Entities, data-model | the spec had the whole new plan in the note, the data model only its fingerprint | the spec says fingerprint |
| C1 | Coverage | LOW | FR-009 | "the folder's content" had no test | T001 lists the folder after a success |

| Requirement | Tasks |
|---|---|
| FR-001, FR-002 | T001, T004, T005 |
| FR-003, FR-006 to FR-008 | T004, T008 |
| FR-004, FR-005 | T006, T008 |
| FR-009 | T001, T009 |
| FR-010 | T001, T004 |
| SC-001, SC-002 | T002, T003 |
| SC-003, SC-004 | T009 |

Constitution: no conflict. Requirements and criteria: 14, with a task: 14. Critical: 0.
