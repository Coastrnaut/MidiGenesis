# /speckit-analyze MG-365 (2026-11-30)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| F1 | Underspecification | LOW | spec.md Edge Cases | "Candidate already labelled stale" interplay: rebase only when no read dependency changed - consistent with FR-001 (read reasons conflict). | None. |
| F2 | Terminology | LOW | data-model.md | "invalid" outcome is represented as a conflict of kind recheck (spec Key Entities lists invalid separately). | Treat "invalid" as the recheck conflict; noted. |

Coverage: FR-001 T006,T007; FR-002 T006; FR-003 T003,T006; FR-004 T007,T008; FR-005 T009,T010; FR-006 T003; FR-007 T003; SC-001 T007; SC-002 T003; SC-003 T003.

Constitution: no issues. Metrics: 7 requirements, 3 success criteria, 12 tasks, coverage 100%, critical 0.
