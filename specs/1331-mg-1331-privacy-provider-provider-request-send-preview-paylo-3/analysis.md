# Analysis: MG-1331 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | tasks T007 vs spec US2 scenario 3 | T007 also accepted `studio.usage.endpoint`, which exits 2, not 7; every listed form parses, so only not-loopback (7) is correct | T007 expects exit 7 `studio.provider.not_loopback` only |
| U1 | Underspecification | LOW | T008, edge case "no form resolves" | Which forms reach the stand-in differs by platform (`0.0.0.0` fails on Windows) | Already covered: at least 1 must reach it, else the proof fails naming the platform |
| D1 | Dependency | LOW | Part B (T005-T006) | Needs MG-1329 built | Stated in tasks; lead ruling: fold into MG-1329 T004 if unbuilt |

Coverage: FR-001..009 and SC-001..004 each map to tasks (FR-001/002/005/006 T002-T003; FR-003/004 T005-T006; FR-007/008
T007-T009; FR-009 all tests). 11 tasks. Constitution: Qt-free core for A and B, no provider calls, replay unchanged,
no silent switch or resend, no metric rows. Critical issues: 0.

## Second run, before the build (2026-12-22)

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| E1 | Coverage | HIGH | FR-010 | The word shown per pinned call had no task | T012 added |
| F1 | Inconsistency | MEDIUM | T010 | "No interface change" was no longer true (`pinStatus`) | T010 regenerates the index |
| F2 | Inconsistency | LOW | T008, Clarifications | The task connected to names too | T008 connects to address forms only |

10 FR, 4 SC, 12 tasks, 0 critical, 0 unmapped tasks.
