# Specification Analysis Report: MG-1277

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| I1 | Inconsistency | LOW | spec.md SC-003, US3 | "20 existing checks" undercounts: the test also has E36-C10, E36-C10-PROBES and shared blocks | Fixed: wording names all existing checks |

**Coverage**

| Requirement | Has task? | Tasks |
|---|---|---|
| FR-001 dotted match | yes | T002, T004 |
| FR-002 bare fallback | yes | T004, T006 |
| FR-003 consume once | yes | T004, T002 (violations 1) |
| FR-004 steps stay cases | yes | T005 |
| FR-005 grants / unmatched unchanged | yes | T006 (E36-13 grant, existing checks) |
| FR-006 offline, no rerun | yes | T001-T006 use planted folders only |
| SC-001..SC-003 | yes | T002, T005, T006 |

Constitution: no conflicts (offline, C++ only, test-first with planted failure).
Metrics: 6 FR, 3 SC, 6 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.
Next: proceed to implement.
