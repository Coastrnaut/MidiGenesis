# Specification Analysis Report: MG-1134 FS-C fullsong records and resume

Run 2026-12-11 (speckit-analyze, autonomous); HIGH findings fixed in the same commit.

| ID | Category | Severity | Location(s) | Summary | Disposition |
|----|----------|----------|-------------|---------|-------------|
| C1 | Inconsistency | HIGH | spec FR-001, data-model, research R6, tasks T004/T010 | The settings line and the kept-song name used a fullsong "seed" option; fullsong has none (`rv` option table). | Fixed: seed dropped from the settings line, kept song named `<unit>_s0.mid`, Assumption updated. |
| C2 | Coverage | HIGH | spec FR-001 | Options on main that change requests or limits (`tool-subset`, `tool-turns`, `request-bytes`, `tool-result-bytes`, `guard-families-sha256`, `mock-fail-window`, `target`) were not in the settings line. | Fixed: FR-001 and data-model list them; the line covers every request- or limit-changing fullsong option. |
| A1 | Ambiguity | MEDIUM | spec FR-004 "aisong types" | Types are pinned only in the fixture. | Accepted: `fx/aisong-fields.json` (T003) is the single source and the test reads it. |
| U1 | Underspecification | MEDIUM | tasks T004 | Comparing a record "before this feature" needs a baseline. | Accepted: T007 compares with the same run's record minus the two new blocks (stated in T007). |
| D1 | Dependency | LOW | tasks | Every implement task waits on MG-1127. | Stated in tasks.md header and Dependencies. |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T004, T005 |
| FR-002 | T004, T005 |
| FR-003 | T004 (uses MG-1127) |
| FR-004 | T003, T007, T008 |
| FR-005 | T007, T008 |
| FR-006 | T009, T010 |
| FR-007 | T009, T010 |
| FR-008 | T011, T012, T015 |
| FR-008a | T004, T006, T011 |
| FR-009 | T002 (temporary-folder helpers), all slots |

Success criteria SC-001..SC-006 map to slots resume (1-3), result_fields (4), kept_song (5), qualify_* (6).

Metrics: 11 requirements, 15 tasks, 100% coverage, 0 critical, 2 high (fixed), 2 medium (accepted), 1 low.
Constitution: no conflict (plan Constitution Check).
