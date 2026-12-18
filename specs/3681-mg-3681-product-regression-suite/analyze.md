# Analysis: MG-3681

- **Coverage**: FR-001 T005 (and the case table); FR-002 T005 and T003 (labels); FR-003 T001, T003; FR-004 T003 and
  T004; FR-005 T006; SC-001 table; SC-002 T006; SC-003 T007. 8 of 8 covered.
- **Findings**: none of high severity.
  - A1 (LOW): the route-fallback and the Python-only rows are open gaps by ruling. They are recorded, not tasks.
- **Constitution**: no conflict.

## Re-analysis (2026-12-18, spec set backfill)

Read-only pass over spec, plan, tasks, the case table and the new research, data model and quickstart.

| ID | Category | Severity | Location | Summary | Resolution |
|---|---|---|---|---|---|
| A2 | Inconsistency | LOW | spec FR-001 vs contracts/cases.md | FR-001 names three statuses; the table also uses `gap` and `rule` | data-model.md records both as readings of FR-001 (lead ruling of 17 Dec; FR-004) |
| A3 | Inconsistency | LOW | plan.md Summary | "Five new regress.* ctests"; seven exist after the follow-up (silent_140, length_141, route_fallback) | recorded in tasks T008-T009 and research R2, R6; plan kept as written |

Coverage unchanged: 8 of 8 (FR-001..FR-005, SC-001..SC-003), plus the follow-up T008-T010. No critical finding;
constitution: no conflict.
