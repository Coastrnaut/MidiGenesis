# Specification Analysis Report: MG-1696 AC-1

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | LOW | spec.md FR-002 | The parenthetical "(track order within the song's section order)" states an order the compose report does not promise; the contract says "the report's order". | Drop the parenthetical; keep "the compose report's order" (applied as a lead wording fix). |
| U1 | Underspecification | LOW | tasks.md T007 | Whether the new GUI test needs a dropped-list row is decided at build time. | Keep as written; T007 checks the core filter. |

## Coverage

| Requirement | Has task | Tasks |
|---|---|---|
| FR-001 | yes | T001, T003, T005 |
| FR-002 | yes | T001, T002 |
| FR-003 | yes | T005 (noFallbackNoLine) |
| FR-004 | yes | T004 |
| FR-005 | yes | T003 (no metadata write), T005 |
| FR-006 | yes | T001 |
| FR-007 | yes | T003, T005 |
| SC-001..003 | yes | T005, T006, T007 |

Constitution: no conflict (Qt-free helper, offline test, no output change).

Metrics: 7 requirements, 3 criteria, 7 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0, high 0, low 2.
