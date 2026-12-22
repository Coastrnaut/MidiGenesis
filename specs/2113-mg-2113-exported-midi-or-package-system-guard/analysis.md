# Specification Analysis Report: MG-2113

Read-only pass over spec.md, plan.md and tasks.md on 2026-12-22; findings then fixed.

| ID | Category | Severity | Location(s) | Summary | Fix applied |
|----|----------|----------|-------------|---------|-------------|
| U1 | Underspecification | MEDIUM | plan §d, T014 | A record the first export writes into the workspace would make a second archive differ for a reason other than the clock | research R4 and T014: two copies of the same workspace, one export from each |
| U2 | Underspecification | MEDIUM | T007, SC-002 | What to do if the new check finds a real exporter fault was open | T007: fix within the part when under an hour, else report a new item; never relax the check |
| A1 | Ambiguity | LOW | Spec §Input AC-5 | Ledger text cut off; test name provisional | Kept flagged in spec and T001 for the lead |
| S1 | Scope | LOW | plan §Summary | About 9 h in one id | Five parts MG-2113a..e proposed (T001) |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T003, T004 |
| FR-002 | T005, T006, T007 |
| FR-003 | T002, T008-T011 |
| FR-004 | T002, T012-T014 |
| FR-005 | T015, T016 |
| FR-006 | T002, T011, T017 |
| FR-007 | all tests are offline (no provider) |
| SC-001..SC-005 | T004, T006, T011, T014, T016 |

Constitution: no conflict (Qt-free, offline, three-platform proof, opt-in MGL statement, no metric rows). Unmapped tasks: none.
Metrics: 7 FR + 5 SC, 17 tasks, coverage 100%, critical 0, high 0.
Next: lead allocates MG-2113a..e and confirms the AC-5 test name; then implement part by part.
