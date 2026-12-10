# Analysis: MG-1041 (spec, plan, tasks)

Run 2026-12-09 through `/speckit-analyze`. Read-only pass; this file records the findings and how each was handled.

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| U1 | Underspecification | MEDIUM | spec US2-5, FR-007; tasks T011 | On Windows a read-only folder attribute does not stop file creation, so "read-only parent" cannot be produced reliably in a test. | Accepted: T011 simulates the write failure with the existing `failAfterFile` hook (expected `bundle.io`, staging of this call removed); a real permission case is optional and skipped with a printed reason if the platform cannot produce it. |
| C1 | Coverage | MEDIUM | Clarifications Q2; tasks T008 | The library batch export and the album export now get `bundle.exists` when a folder already exists; their callers may have relied on silent replacement. | Accepted: T008 checks both callers; if one re-exports into the same folder by design it gets an explicit replace choice and the change is reported to the lead. |
| I1 | Inconsistency | LOW | Clarifications Q5 | `generation_settings.json` is listed both as byte-identical and as having build-dependent fields. | Accepted as intended: identical on one build, different across builds; the `identity` text says so. |
| D1 | Dependency | LOW | plan Constraints; tasks header | `mainwindow.cpp` is shared with MG-1077 (S19). | Accepted: the edit stays inside `exportBundleTo`; noted for the lead. |

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001 unique staging | T005, T009 |
| FR-002 refuse without replace | T004, T005, T009 |
| FR-003 swap and restore | T004, T005, T009 |
| FR-004 CLI and Studio consent | T006, T007 |
| FR-005 safe names, `..` refused | T010, T011 |
| FR-006 identity | T012, T013 |
| FR-007 hand-typed outcomes | T002, T009, T011, T013 |
| FR-008 error codes | T004, T005 |
| SC-001..SC-004 | T009, T011, T013, T015 |

Metrics: 8 FR, 4 SC, 16 tasks, coverage 100%, 0 ambiguities left open, 0 duplicates, 0 critical.
Constitution: no conflict (core stays Qt-free; no silent destructive action; test-first).

Next: implement only after the lead reports MG-1025 and MG-1040 done (S17 order).
