# Analysis: Score dynamics marks (MG-3917), 2026-12-22

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | MEDIUM | tasks.md T009 | "compare with the old code path" cannot be run once the code has changed. | Implement T009 as: the score of a song whose runs are all below the thresholds equals the score of the same song with no controller events (controllers never change the score otherwise), plus the fidelity pins. This also covers US2/AC2. |
| C1 | Coverage | LOW | spec US2/AC2 | Sub-threshold runs have no task by name. | Covered by U1's reading of T009. |

**Coverage**: FR-001 T004, FR-002 T005, FR-003 T006, FR-004 T008, FR-005 T007 and T003 (structure check, read-back), FR-006 T001
and T009; SC-001 T003, SC-002 T003, SC-003 T001 and T009, SC-004 T003 and T010. 6/6 FR and 4/4 SC covered (100%).
**Constitution**: Qt-free core (mg_core only), deterministic, a planted fault, the report names what is left. No issue.
**Metrics**: 6 requirements, 4 success criteria, 10 tasks, 0 ambiguities, 0 duplications, 0 critical.
**Next**: proceed to implement and read T009 as in U1.
