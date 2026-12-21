# Specification Analysis Report: MG-3782

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | plan.md, tasks.md T005/T007 | The new Inspector label may need a capability-map or UX inventory row; plan says "no editing control" but does not say whether the inventory lists read-only labels. | T007 runs the inventory checks and adds a row if they require one. |
| C1 | Coverage | LOW | spec.md FR-007 | Refresh on song change is covered by T005 (refresh) but no test edits the song after load. | The test loads three songs in turn into one window, which exercises the refresh. |

## Coverage

| Requirement | Has task | Tasks |
|---|---|---|
| FR-001 | yes | T001, T002 |
| FR-002 | yes | T003, T004 |
| FR-003..006 | yes | T001, T002, T005, T006 |
| FR-007 | yes | T005, T006 |
| SC-001..004 | yes | T004, T006, T007 |

Constitution: no conflict (Qt-free helpers, read-only display, existing estimator).
Metrics: 7 requirements, 4 criteria, 7 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0, high 0, medium 1, low 1.
