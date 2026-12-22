# Specification Analysis Report: MG-1875

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | LOW | spec Clarifications (recount pairing), plan | The transplant shortens a copied note that runs past the target window, so the recount's length match would miss it | Fixture notes end inside their section; the recount pairs by track, offset and velocity and compares length only for unvaried notes |
| C1 | Coverage | LOW | SC-003 | "existing planted sets unchanged" is covered only through the regression run in T006 | Accept: the construct-levels frozen check and E32 compare frozen hashes |

## Coverage

| Requirement | Has task? | Tasks |
|-------------|-----------|-------|
| FR-001 fraction parameter | yes | T003, T004 |
| FR-002 V = round(f x N), pitched only | yes | T002, T004 |
| FR-003 label fields | yes | T002, T004 |
| FR-004 no band | yes | T004 (no tolerance field), T002 |
| FR-005 determinism | yes | T002 |
| FR-006 existing lists unchanged | yes | T004 (new entry point), T006 |
| FR-007 test | yes | T002, T005 |
| SC-001..003 | yes | T002, T006 |

Constitution: mg_core Qt-free (T005 links mg_core only); labels from construction; historical sets unchanged. No issues.

Metrics: 10 requirements, 6 tasks, 100% coverage, 0 ambiguities, 0 duplicates, 0 critical.

Next: proceed to implement (LOW findings only).
