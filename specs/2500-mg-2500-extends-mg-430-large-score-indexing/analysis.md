# Analysis: MG-2500 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| A1 | Inconsistency | MEDIUM | spec US1 Independent Test vs scenario 3-4 | The independent test asserted active p95 < full p95 unconditionally; scenarios 3-4 limit time bounds to optimised builds. | Fixed: "in optimised builds". |
| A2 | Ambiguity | LOW | tasks PF-3 | "MG-430 reverted" did not say which behaviour the planted fault removes; track reuse in `Scene::rebuild` is the MG-551 follow-up on the MG-430 index. | Fixed: PF-3 names the reuse it removes. |

Coverage: FR-001 T002/T004/T005, FR-002 T005, FR-003 T003, FR-004 T007, FR-005 T003/T004, FR-006 T005, SC-001 T005/T006,
SC-002 T003. 8/8 covered. Constitution: Qt-free core, no provider, no registry or CHART change; no conflict.
Metrics: 6 FR + 2 SC, 7 tasks, coverage 100%, critical 0, high 0. No split (about 1.5 h).
