# Specification Analysis Report: MG-3013

Run: 2026-12-22, after speckit-tasks.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | plan.md Summary, tasks.md T004 | The helper was placed in specialist_stage.h, which does not include coordinator.h, yet takes SessionUsage, RoleOutcome and SessionStatus | Declare it in coordinator.h next to roleOutcomeOf and implement it in coordinator.cpp |
| E1 | Coverage | MEDIUM | spec.md FR-006, tasks.md T008/T012 | The old-record route (no reasons) had no GUI test | Add the no-reason restored record case to the rolesLine slot |
| U1 | Underspecification | LOW | tasks.md T003 | "The stored fixture string written before this change" named no source | Copy today's sessionRecordToJson output into the test as a literal before T005 lands |

**Coverage**: FR-001 T006, T007; FR-002 T006, T007; FR-003 T002, T004; FR-004 T008, T009; FR-005 T003, T005, T010; FR-006 T003, T008, T012; FR-007 T008, T011; FR-008 PF-1..PF-5 across T002, T003, T006, T008; FR-009 all tests offline. SC-001 T006; SC-002 T008; SC-003 T003; SC-004 PF list. Coverage 100%.

**Constitution**: Qt-free core kept (helper and record in mg_core); offline; stored data compatible. No conflict.

**Metrics**: 9 FR, 4 SC, 14 tasks, coverage 100%, ambiguities 0 after fixes, duplications 0, critical 0.

## Resolution (applied)
I1, E1, U1 fixed in plan.md and tasks.md. Re-check: 0 open findings.
