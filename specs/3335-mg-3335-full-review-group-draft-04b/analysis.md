# Analysis: MG-3335 (2026-12-22)

## Findings

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | tasks T005, spec US4 scenario 2 | The file-time case (AC-6) was in the core check, which sees bytes only, so it could never fail | Moved to the CLI cases in smf_cli.cmake (T008). The header says which test holds AC-6 |
| C1 | Underspecification | LOW | tasks T001 | "two callers" of `place`; there is one (smf_located.cpp:96) | Corrected |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T003 |
| FR-002 | T004, T007 |
| FR-003 | T003, T005 |
| FR-004 | T004 |
| FR-005 | T007, T008 |
| FR-006 | T008 |
| FR-007 | T010 |
| SC-001 | T005, T008 |
| SC-002 | T005 |
| SC-003 | T008 |

Each of the 10 source asks has its own case: AC-6 in cli.r7_smf, the other nine in `backlog.mg3335.*`.

## Constitution and result

- No constitution conflict. mg_core stays Qt-free, and the command writes no files.
- 0 critical, 0 high, 1 medium and 1 low. Both are fixed.
