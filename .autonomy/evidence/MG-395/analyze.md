# /speckit-analyze MG-395 (2026-12-01)

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| I1 | Inconsistency | MEDIUM | spec FR-003 vs one-roll decision (MG-393) | A timeline above the roll in Edit and the Arrange timeline would be two timeline views | Accepted: both are read-only views over the document sharing one selection and playhead (no second owner); recorded in the plan |
| G1 | Coverage | LOW | checklist CHK010 | Key conflicts of Ctrl+Shift+L not stated | Keyboard map test refuses duplicate window keys; Ctrl+Shift+L unused in MG-527 table |
| U1 | Underspecification | LOW | US4 | Restart persistence of layouts depends on window geometry | Test checks dock visibility after restore, not pixel geometry |

Coverage: FR-001 T006; FR-002 T003,T006; FR-003 T007,T008; FR-004 T005,T002; FR-005 T007; FR-006 T009; FR-007 T010.
SC-001 T003; SC-002 T002,T003; SC-003 T010; SC-004 T003.

Metrics: 7 FR + 4 SC, 12 tasks, coverage 100%, 0 open ambiguities, 0 duplications, 0 critical, 0 high. Proceed.
