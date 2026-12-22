# Specification Analysis Report: MG-2178

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| A1 | Underspecification | MEDIUM | tasks.md T004, plan.md Technical Context | Named content_hash.h as the SHA-256 helper; it only has blob content hashes. The plain helper is `sha256Hex` in core/project.h | T004 and plan point to `sha256Hex` |
| A2 | Underspecification | MEDIUM | tasks.md T011 | Qt-free program registration pattern not named | T011 names `mg_test_program(mg_core_tests ...)` as in tests/candidate_comparison.cmake |
| A3 | Inconsistency | LOW | spec.md Requirements | FR-008 listed after FR-010 | FR-008 moved before FR-009 |
| A4 | Inconsistency | LOW | spec.md FR-006, plan, contract | "user guide" vs docs/cli/README.md (the command reference, where the validate row lives) | FR-006 says the command reference |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T003, T004, T005 |
| FR-002 | T004, T006 |
| FR-003 | T006, T007 |
| FR-004 | T003, T009 |
| FR-005 | T006 |
| FR-006 | T010 |
| FR-007 | T006 (read-only), T008 |
| FR-008 | T006 (existing check kept), regression regex |
| FR-009 | T008 |
| FR-010 | T004, T006, T007 |
| SC-001 | T007 |
| SC-002 | T009 |
| SC-003 | T007 |
| SC-004 | T012 |

Constitution: no conflict (Qt-free core unit, additive migration, read-only validate, honest limit stated).
Unmapped tasks: T001, T013 (process). Metrics: 10 FR, 4 SC, 13 tasks, coverage 100%, 0 critical, 4 findings all fixed.
