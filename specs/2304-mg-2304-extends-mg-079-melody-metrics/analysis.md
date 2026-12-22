# Analysis: MG-2304 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| U1 | Underspecification | HIGH | tasks T009 | The bundle task was self-contradictory (several alternative test routes in one task). | Fixed: T009 only adds the two options and copies them; the bundle path is covered by T010. |
| I1 | Inconsistency | MEDIUM | tasks T010 | The US3 core check sat in the US2 test file, so the proposed split MG-2304b would depend on MG-2304a's file. | Fixed: own file `mg2304_screen_restrict_check.cpp`, test `backlog.r8_031.ac03_bundle`; regex now `^backlog\.r8_031\.ac0[1-3]` in tasks and quickstart. |
| A1 | Ambiguity | LOW | tasks T004 | "catalogue or fixed list" for the expected melody ids. | Fixed: a fixed list copied from the registry. |

Coverage: FR-001 T004/T005, FR-002 T011, FR-003 T006-T010, FR-004 T004/T006/T010/T012, FR-005 T012; SC-001 T004,
SC-002 T011, SC-003 T006. 8/8 covered. Constitution: Qt-free core, offline, no registry row, values unchanged; no
conflict. Needs research ruling (not planned): only if FR-002's equality fails (a change to melody.motif_recurrence).
Metrics: 5 FR + 3 SC, 12 tasks, coverage 100%, critical 0, high 1 (fixed).
