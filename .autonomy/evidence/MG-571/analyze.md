# MG-571 /speckit-analyze report (read-only pass, 2026-12-01)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Inconsistency | MEDIUM | spec FR-002, plan Design | Spec lists the licensing area features (MG-123, MG-133, MG-135, MG-299); plan adds owner sub-gate MG-579, which is a later feature (pending). | Keep: a later feature's pending sub-gate is listed as owner-pending, never passed; note in the gate document. |
| F2 | Underspecification | MEDIUM | spec Edge Cases | Real runs still in progress elsewhere (MG-375 full, MG-286) | Covered by clarification 5 (ledger only); no change. |
| C1 | Coverage | LOW | checklist CHK020, tasks T017 | Prior regression coverage is only the governance/docs suite run. | Acceptable for a tooling-only feature (no C++ change). |
| A1 | Ambiguity | LOW | spec FR-004 | "context" notes vs findings | Plan fixes context to workflow Qt versions and similar facts; fine. |

Coverage: FR-001 T013/T017; FR-002 T005; FR-003 T004/T005; FR-004 T004/T005; FR-005 T007/T008; FR-006 T006/T007/T009;
FR-007 T009/T010; FR-008 T004/T009; FR-009 T011/T012; FR-010 T013. SC-001 T017; SC-002 T004..T013; SC-003 T009; SC-004 T007.

Constitution alignment: no issue (no network, read-only, test-first, no quality claim).

Metrics: 10 FR, 4 SC, 17 tasks, coverage 100%, ambiguity 1, duplication 0, critical 0, high 0. Proceed to implement.
