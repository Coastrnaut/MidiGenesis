# /speckit-analyze MG-468 (2026-12-01)

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| U1 | Underspecification | MEDIUM | spec Edge Cases "candidate fails verification" | no task builds a corrupt-candidate fixture | the loader returns the `cand.*` error (session-level error shown in the panel); per-card error display deferred, recorded as a limit |
| U2 | Underspecification | LOW | checklist CHK019 | no explicit bound for many tasks | bounded by kMaxPlannedTasks (512); one candidate read per task |
| I1 | Inconsistency | LOW | spec FR-008 "role catalog selection MAY set the filter" | panels are not wired together (not docked) | `setRoleFilter(role)` is the seam; wiring left with docking |

Coverage: FR-001 T004,T005,T008; FR-002 T004,T005; FR-003 T004,T006; FR-004 T004; FR-005 T004,T006; FR-006 T004;
FR-007 T006; FR-008 T008,T009; FR-009 T004,T008; FR-010 T007,T008,T009; FR-011 T008,T009. SC-001..SC-004 T004,T006,T008.
11 FR + 4 SC; 11 tasks; coverage 100%; critical 0; high 0.
Constitution: V (mocks never real) and VI (unknown stays unknown) covered by T006; read-only snapshots (Studio 2.0).
