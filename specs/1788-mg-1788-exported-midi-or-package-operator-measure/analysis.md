# Specification Analysis Report: MG-1788

Read-only pass over spec.md, plan.md and tasks.md on 2026-12-22; findings then fixed.

| ID | Category | Severity | Location(s) | Summary | Fix applied |
|----|----------|----------|-------------|---------|-------------|
| U1 | Underspecification | MEDIUM | spec FR-005, plan Design 4 | `--dry-run` exists only for the studio commands (`inv.dryRun`, studio_core.h:318); FR-005 read as if all five had it | FR-005 names the three studio commands |
| I1 | Inconsistency | LOW | spec context table, older CLI row | "mixed" did not say that `midi-export` already creates folders (MG-1520, cli.midi_export.creates_folders) | Row names it; T002 runs that test after the helper move |
| C1 | Coverage | LOW | FR-008 | No task only for "bytes unchanged" | Covered by T002 and the touched-area regex (export_take, studio album, production tests compare bytes); no new task |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T003, T004, T005, T006, T007 |
| FR-002 | T001, T003-T007 (planted faults) |
| FR-003 | T008 |
| FR-004 | T003, T004, T005 (placement) |
| FR-005 | T005, T006 |
| FR-006 | T005, T006 (validity case) |
| FR-007 | T010 |
| FR-008 | T002, T012 |
| SC-001..SC-004 | T006-T008, T012 |

Constitution: no conflict (helper stays Qt-free in mg_core; no product fault switch). Unmapped tasks: none.
Metrics: 8 FR + 4 SC, 12 tasks, coverage 100%, ambiguity 0 open, duplication 0, critical 0.
Next: ready for implement as MG-1788a; MG-1788b needs allocation by the lead.
