# Analysis: MG-1349

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| I1 | Inconsistency | MEDIUM | spec FR-004, US1 scenario 2 vs tasks T005 | FR-004 claimed any send path with an unlisted schema is caught, but the test can only compare what the known builders return (the tool set by name, the critic diff reply) | FR-004 and the scenario narrowed to the tool set and the critic diff builder; a new builder joins the list in its own change (fixed) |
| C1 | Coverage | LOW | spec Edge Cases (recursive reference) | No planted case for a recursive reference | Recursive `$ref` plant added to T006 (fixed) |
| U1 | Underspecification | LOW | tasks T003 | `criticDiffRequest` with empty arguments could hit the template renderer's empty-value handling | Planted placeholder values named in T003 (fixed) |

Coverage: 8 FR, 4 SC, 10 tasks; every FR and SC maps to a task (FR-001 T002/T003; FR-002 T004/T005; FR-003 T004/T006;
FR-004 T005; FR-005 T006; FR-006 T007; FR-007 T009; FR-008 T003/T005; SC-001 T005; SC-002 T006; SC-003 T007; SC-004 T010).
Name note: the ledger name says "critique report, system: persist"; persisted critique reports stay unchanged (FR-007),
the schemas in scope are those whose replies are persisted. Constitution: clean (Qt-free, nothing sent, no schema or golden
changed). Critical: 0. After the fixes: 0 open findings.
