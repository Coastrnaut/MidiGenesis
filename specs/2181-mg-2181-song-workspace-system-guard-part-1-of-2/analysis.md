# Specification Analysis Report (MG-2181)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | tasks.md T005 | The store's foreign key refuses an unknown session id, so a stored "missing session" checkpoint cannot be built through the service | Classify an unsaved record that names a session id the song does not have (the classification reads only); note it in the check |
| A1 | Ambiguity | LOW | tasks.md T008 | "digest equal with and without clashes field use" is loose | Read as: the digest of a batch does not change when crossRoleClashes is filled (computed from the same report with the list cleared) |

**Coverage**

| Requirement | Has task? | Tasks |
|-------------|-----------|-------|
| FR-001 | yes | T003 |
| FR-002 | yes | T001, T002, T005 |
| FR-003 | yes | T004, T005 |
| FR-004 | yes | T006 |
| FR-005 | yes | T007, T008 |
| FR-006 | yes | T009, T010 |
| FR-007 | yes | T010 |
| SC-001..SC-005 | yes | T003, T005, T006, T008, T010, T011 |

Constitution: no conflict (single service, Qt-free core, no silent restore, no network).
Unmapped tasks: none. Metrics: 7 FR, 5 SC, 12 tasks, coverage 100%, 1 ambiguity, 0 duplicates, 0 critical.
Next: implement, applying U1 and A1 as read above.
