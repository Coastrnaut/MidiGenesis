# MG-564 /speckit-analyze report (2026-12-01)

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| U1 | Underspecification | MEDIUM | plan Summary, tasks T008 | Repairs are conditional on the first run (unknown before running) | Acceptable for a fault campaign; any repair appended as convergence tasks |
| C1 | Coverage | LOW | SC-005 "damaged copy" | Damaged copies may gain empty journal side files when opened read-only | Hash the main file only; side files are not part of the copy's content |

Coverage: FR-001 T004; FR-002 T005; FR-003 T006; FR-004 T007; FR-005 T009; FR-006 T004-T009; FR-007 T010; FR-008
T004/T007. SC-001..005 covered. Metrics: 8 FR, 5 SC, 12 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.
Constitution: no conflict. Next: implement.
