# MG-581 /speckit-analyze report (read-only pass, 2026-12-01)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Underspecification | MEDIUM | spec FR-003 | Owner actions cover REAL_GATES sub-gates; owner decisions (OD-3 open, OD-4 hold) are not sub-gates. | List them in Owner actions too (prose rows); checker requires sub-gates only. |
| F2 | Coverage | LOW | checklist CHK014 | Privacy (no personal paths) only in plan rule H9. | Keep H9 in the checker. |

Coverage: FR-001 T004; FR-002 T004; FR-003 T004; FR-004 T006; FR-005 T007; FR-006 T005; FR-007 T002/T003/T009/T011.
SC-001..SC-004 T002/T011. Constitution: no issue. Metrics: 7 FR, 4 SC, 11 tasks, coverage 100%, critical 0, high 0.
