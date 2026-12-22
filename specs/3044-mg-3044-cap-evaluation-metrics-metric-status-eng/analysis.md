# Analysis: MG-3044 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| A1 | Inconsistency | MEDIUM | data-model.md vs tasks T004/T005 | `not_looked_up` was set only for songs with a lead value, but the summary counts every unreadable song there | `not_looked_up` is now set on every io or parse failure (with or without a map line), in data-model.md and T004; T005 counts by `leadState` only |
| A2 | Underspecification | LOW | tasks T008 | expected counts for the existing 10-row list were partly implicit | T008 now names them: mapped 2, no_match 1, not_looked_up 2 (missing.mid, broken.mid), missing 5 |
| A3 | Coverage | LOW | spec SC-003 | the existing failed-row check matches the prefix only (metrics_batch_cli.cmake:88; metrics_batch_check.cpp:209,219) | kept; the new state word follows the prefix |

Coverage: FR-001 T003/T004/T006; FR-002 T004/T006/T008; FR-003 T005/T008; FR-004 T004/T009; FR-005 T007; SC-001 T006; SC-002 T007; SC-003 T008/T009. 5 FR + 3 SC, 9 tasks, 100%.
Constitution: no conflict (Qt-free core; no metric, value or registry change; range_profile reads only ok rows, src/analysis/range_profile.cpp:370). Ambiguities 0 after A1, duplications 0, critical 0.
