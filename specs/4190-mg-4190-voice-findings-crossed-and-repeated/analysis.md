# Analysis: MG-4190 (spec, plan, tasks)

| ID | Category | Severity | Location | Summary | Applied |
|---|---|---|---|---|---|
| I1 | Terminology | LOW | spec Key Entities, contract | marks written in words in the spec and as `crossed_parts` etc. in the contract | spec names both forms |
| U1 | Underspecification | MEDIUM | tasks T012 | "every committed voice test song has no counted key" is false when a song has a crossing | T012 compares song (b) with the T001 before-state and keeps observation counts of all songs |
| C1 | Coverage | LOW | FR-009, T007 | AC-3 on the person's way was only implied by song (b) | T007 names it |
| C2 | Coverage | LOW | FR-005, T009 | true unresolved leading tones are checked in the core check only, not through the command | accepted: the command path is shared with T010 |

Coverage: FR-001 T005 T008 T011; FR-002 T005 T006 T007; FR-003 T005 T006(d); FR-004 T008 T009 T010; FR-005 T006(b,c)
T009(f,g); FR-006 T002 T003 T013; FR-007 T003 T012; FR-008 plan table, T001, T013; FR-009 T007 T010 T015; FR-010 T007 T014 (text output prints the result document; spec, contract and T014 corrected during implement planning).
SC-001 T006 T007; SC-002 T009 T010; SC-003 T011 T012; SC-004 T006 T009; SC-005 T015.
Constitution: no conflict (Qt-free core kept, no metric or registry change, synthetic songs only).
Requirements 10 FR + 5 SC, tasks 15, coverage 100%, critical 0.
