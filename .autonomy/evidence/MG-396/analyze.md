# /speckit-analyze MG-396 (2026-12-01)

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| I1 | Inconsistency | MEDIUM | FR-002 "both shells" vs migration flag | Routing Play/Stop through the dispatcher changes a classic code path | Accepted: same handler, same keys, menu objects unchanged (like MG-392 Undo/Redo); classic transport tests are in T011 regressions |
| U1 | Underspecification | LOW | FR-004 tempo text | Fractional tempo format | Contract: "120 BPM"; two decimals only when fractional |
| G1 | Coverage | LOW | CHK008 | Ctrl+L conflicts | No existing window or panel key uses Ctrl+L (source search); keyboard map test refuses duplicates |

Coverage: FR-001 T005; FR-002 T006,T008; FR-003 T003,T005; FR-004 T007,T002; FR-005 T005,T008; FR-006 T008;
FR-007 T003. SC-001 T003; SC-002 T002; SC-003 T003; SC-004 T011.

Metrics: 7 FR + 4 SC, 11 tasks, coverage 100%, 0 open ambiguities, 0 duplications, 0 critical, 0 high. Proceed.
