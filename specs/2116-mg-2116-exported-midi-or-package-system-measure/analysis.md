# Specification Analysis Report: MG-2116

Read-only pass over spec.md, plan.md and tasks.md on 2026-12-22; findings then fixed.

| ID | Category | Severity | Location(s) | Summary | Fix applied |
|----|----------|----------|-------------|---------|-------------|
| U1 | Underspecification | MEDIUM | spec Edge Cases; song.cpp:1245 | MG-2024 copies an earlier section's humanized notes into sharing sections after humanization; the spec did not say what the arc does there | Edge case added (the copy carries the source arc, aligned at its start); T008 case (e) |
| U2 | Underspecification | LOW | spec Edge Cases | The final-chorus lift and lyric edits run after humanization | Edge case states they are unchanged and may raise velocities |
| A1 | Ambiguity | LOW | SC-001 | The arc is measured with the random spread at zero | Already in Assumptions; T008 (a) and (e) set spread 0 |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T004, T007 |
| FR-002 | T002, T003, T005, T008 (a, e) |
| FR-003 | T001, T003, T008 (b, c) |
| FR-004 | T006, T008 (d) |
| FR-005 | T005, T007 |
| FR-006 | plan Constitution Check; no task changes a metric (T010 reports it) |
| SC-001..SC-003 | T008, T009 |

Constitution: no conflict (Qt-free core, offline, no historical fixture changes, no metric row per decision 325).
Unmapped tasks: none. Metrics: 6 FR + 3 SC, 10 tasks, coverage 100%, critical 0.
Next: ready for implement (about 1.5 h, no split). Experiment-lane use of the option needs a research ruling.
