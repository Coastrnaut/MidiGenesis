# Specification Analysis Report: MG-1567

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| E1 | Coverage | MEDIUM | tasks.md T007-T009 | The view's marks and descriptions are not asserted by the acceptance check (Qt-free). | The check asserts `authorMark`/`authorWords`/`trackAuthorshipText`, which the view prints verbatim; the layered roll suites guard that the view still builds and draws. |
| U1 | Underspecification | LOW | spec.md Edge Cases | Undo of a model version by the person: notes return to their earlier authors through the restore rule. | Covered by the restore case in T005. |

## Coverage

| Requirement | Task IDs |
|-------------|----------|
| FR-001 | T003, T007 |
| FR-002 | T003, T005 |
| FR-003 | T004, T005 |
| FR-004 | T002, T007 |
| FR-005 | T007, T009 |
| FR-006 | T004 (read calls only) |
| FR-007 | T008 |
| SC-001, SC-002 | T005 |

Constitution: no conflict. Metrics: 7 FR + 2 SC; 11 tasks; coverage 100%; critical 0.

Next: proceed to implement.
