# Specification Analysis Report: MG-3722

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec FR-006, tasks T011 | Moved goldens are unknown until the targeted tests run; the Readers section has a placeholder line for them. | T011 fills the Readers note with each moved golden (or "none") before merge. |
| C1 | Coverage | LOW | spec SC-004, tasks T010 | SC-004 (no lane margin > 12 without a diagnostic) is shown only on the v1 census in the rerun record. | Keep; T008 tests the diagnostic rule itself. |
| I1 | Inconsistency | LOW | ledger scope "widen the shared instrument range table" vs spec Clarifications | The spec narrows the change to the range check (catalogue unchanged). | Recorded as a lead decision in Clarifications and research R1; report it to research with the rerun. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|---|---|---|
| FR-001 | yes | T005, T008 |
| FR-002 | yes | T004, T006 |
| FR-003 | yes | T004, T006 |
| FR-004 | yes | T007, T008 |
| FR-005 | yes | T009, T002 |
| FR-006 | yes | T011 |
| FR-007 | yes | T011 |
| SC-001 | yes | spec table (no build work) |
| SC-002 | yes | T006, T008, T002 |
| SC-003 | yes | T010 |
| SC-004 | yes | T008, T010 |

Constitution alignment: no issues. Unmapped tasks: none.

Metrics: 7 FR + 4 SC; 11 tasks; coverage 100%; ambiguities 0; duplications 0; critical 0, high 0, medium 1, low 2.

Next action: proceed to implement.
