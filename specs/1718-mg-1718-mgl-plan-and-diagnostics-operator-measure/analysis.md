# Specification Analysis Report: MG-1718

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec FR-009, tasks T008 | Read-only validate has no explicit test check | Add to T008: database file SHA-256 equal before and after validate (applied) |
| U1 | Underspecification | LOW | contract (tools field) | SQLite stores tools as JSON, hash uses names joined by `,` | Keep: the hash is computed from the record, not the stored text; contract already states the form |
| F1 | Inconsistency | LOW | tasks T012 | Version-10 assertions listed by guess | Find them by search at implement time; list in the report |

## Coverage

| Requirement | Has task | Tasks |
|---|---|---|
| FR-001 chain value | yes | T004 T005 T006 |
| FR-002 link value | yes | T004 T005 T006 T010 |
| FR-003 MG-490 rules kept | yes | T005 T006 T014 (existing audit tests rerun) |
| FR-004 additive migration | yes | T001 T002 T011 T012 |
| FR-005 status | yes | T007 |
| FR-006 broken conditions | yes | T004 T008 T010 T011 |
| FR-007 problem + exit 5 | yes | T007 T008 |
| FR-008 JSON/text | yes | T007 T008 |
| FR-009 read-only | yes | T008 (after C1) |
| FR-010 Qt-free core | yes | T004 T013 |
| SC-001..SC-004 | yes | T008 T009 |

Constitution: no conflict (Qt-free core, no dependency, additive migration, honest claim scope).

Metrics: 10 FR + 4 SC, 14 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.

Next: C1 remediated in tasks.md; proceed to implement.
