# /speckit-analyze MG-471 (2026-12-01)

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| U1 | Underspecification | MEDIUM | checklist CHK018 privacy | badges show model labels and opaque profile ids only; not an explicit FR | covered by FR-001 (only stored labels) and the plan's Constitution VII row |
| I1 | Inconsistency | LOW | spec FR-007 "proposal marker details" vs tasks | marker details reuse the card text, which carries the badge via T007 | no separate task needed; noted in converge |
| D1 | Dependency | LOW | plan complexity table | additive field in MG-455's ProposalDetail (owned by the merged MG-452..456 batch) | report as a seam in the final report |

Coverage: FR-001 T004,T005; FR-002 T004,T005; FR-003 T004; FR-004 T006; FR-005 T004; FR-006 T008; FR-007 T007;
FR-008 T004. SC-001 T004; SC-002 T006; SC-003 T004. 8 FR + 3 SC; 10 tasks; coverage 100%; critical 0; high 0.
Constitution: V is the acceptance (mock/replay never models) and is tested on kind, realModel() and text.
