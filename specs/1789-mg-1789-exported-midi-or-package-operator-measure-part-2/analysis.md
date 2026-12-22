# Specification Analysis Report: MG-1789

Read-only pass over spec.md, plan.md and tasks.md on 2026-12-22; findings then fixed.

| ID | Category | Severity | Location(s) | Summary | Fix applied |
|----|----------|----------|-------------|---------|-------------|
| I1 | Inconsistency | MEDIUM | tasks touched-area regex | `^core\.ws_version_diff` and `^cli\.studio_catalog` match no registered test | Replaced by `^core\.workspace_version_diff_standalone$` and `^cli\.catalog` (real names) |
| I2 | Inconsistency | MEDIUM | spec US1 / Edge Cases vs VersionDiff kinds | spec first said "changed" while the counts use modified and moved (fixed at plan time) | Spec uses the four VersionDiff kinds throughout |
| C1 | Coverage | LOW | FR-007 (read only) | No task only for read-only behaviour | Covered by the catalog side effect "read" (T004) and the existing branch check; no new task |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T003, T004, T005 |
| FR-002 | T005 (incl. planted faults) |
| FR-003 | T002, T006, T007 |
| FR-004 | T002, T007 |
| FR-005 | T003 (same diffVersions result) |
| FR-006 | T007 (no-option check) |
| FR-007 | T004 |
| SC-001..SC-004 | T005, T007 |

Constitution: no conflict (pure Qt-free helper in mg_core; no metric registry row, decision 325). Unmapped tasks: none.
Metrics: 7 FR + 4 SC, 10 tasks, coverage 100%, critical 0.
Next: ready for implement (about 2 h, no split).
