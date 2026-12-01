# /speckit-analyze MG-421 (2026-11-30)

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| U1 | Underspecification | MEDIUM | spec FR-006, plan Gesture | Cancellation restores the pre-press selection for note presses/drags; lasso (MG-419) cancellation keeps its existing behaviour | Documented in plan (restore only from Pressed/Dragging); NFR-003 keeps MG-419 unchanged |
| U2 | Underspecification | MEDIUM | spec FR-003 | Start-handle snapping could put the pressed note's start on or past its end | Plan: snapped start at most the last grid position before the end, and >= 1 tick for every selected note |
| I1 | Inconsistency | LOW | spec Assumptions vs research S610 | S610 uses Shift+arrows for keyboard resizing; here Shift+arrows already nudge | Research records the deviation (Alt+Shift / Alt+Ctrl arrows) |
| C1 | Coverage | LOW | tasks T022 | Audition bridge is a lead request outside the MG-421 FRs | Kept as a separate scoped commit after MG-421 |

Coverage: FR-001 T007-T009; FR-002 T003,T006; FR-003 T010,T011; FR-004 T009,T018; FR-005 T012,T017; FR-006 T012,T013,T017; FR-007 T014,T017; FR-008 T003,T005,T014; FR-009 T015,T016,T018; NFR-001..003 T002,T020. SC-001 T012; SC-002 T014; SC-003 T007,T010; SC-004 T003,T017.

Metrics: 12 requirements (9 FR + 3 NFR), 22 tasks, coverage 100%, 0 open ambiguities, 0 duplications, 0 critical, 0 high. Constitution (Qt-free core, test-first, transactional edits, offline, honest claims): aligned. No high-severity issue; proceed to implement.
