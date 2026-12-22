# Specification Analysis Report: MG-1786

Read-only pass over spec.md, plan.md and tasks.md on 2026-12-22; findings then fixed in the files named.

| ID | Category | Severity | Location(s) | Summary | Fix applied |
|----|----------|----------|-------------|---------|-------------|
| I1 | Inconsistency with the code | HIGH | spec FR-004, US2; plan Design 6-7; tasks T009, T011 | The plan moved the production entries to seam, but parity_check.cpp:219 requires an IA seam to name a seam command and `export`'s seam is `exporter::exportBundle`; the move would fail the check, and a planted "seam without call" case would not fail as written | Entries stay divergent with a true reason; split b adds the shared call token; T009 is now the SC-003 text search; clarification replaced |
| C1 | Coverage | MEDIUM | SC-003 | No task counted the stale reason | T009 counts 0 hits |
| U1 | Underspecification | LOW | tasks T005 | the conductor check needs `mg_oracle_smf`; plan names it | no change needed |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T003-T006 |
| FR-002 | T002, T003, T007 |
| FR-003 | T005 |
| FR-004 | T008-T011 |
| FR-005 | T008, T010 (existing report keeps divergent apart) |
| FR-006 | T002, T012 |
| FR-007 | T005 |
| SC-001..SC-004 | T005, T005, T009, T012 |

Constitution: no conflict. Unmapped tasks: none. Metrics: 7 FR + 4 SC, 13 tasks, coverage 100%, critical 0 (1 high fixed).
Next: ready for implement.
