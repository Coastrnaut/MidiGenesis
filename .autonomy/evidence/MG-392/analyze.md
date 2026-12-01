# /speckit-analyze MG-392 (2026-12-01)

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| U1 | Underspecification | MEDIUM | spec FR-001, attached mode | In attached mode the document's song object may be replaced on each commit, so a reference held across publishes may dangle | Clarified (spec Clarifications Q1): views re-read after every publish; the check compares the view's reference with `document()->comp()` at the time of reading |
| I1 | Inconsistency | LOW | spec Edge Cases vs contract | "same revision twice" no-op also requires same song and read-only flag | Contract states full equality; plan matches |
| C1 | Coverage | LOW | SC-004 | Regression coverage relies on existing suites | T015 runs test_studio and test_keyboard_action_map |

Coverage: FR-001 T005,T008; FR-002 T005; FR-003 T005,T007; FR-004 T006; FR-005 T012; FR-006 T009; FR-007 T009,T003; FR-008 T009; FR-009 T008,T010,T011; FR-010 T001,T015. SC-001 T003; SC-002 T003; SC-003 T007; SC-004 T015.

Metrics: 10 functional requirements + 4 success criteria, 15 tasks, coverage 100%, 0 open ambiguities, 0 duplications,
0 critical, 0 high. Constitution aligned (Qt-free core, test-first, honest claims). Proceed to implement.
