# Analysis: MG-1305 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| U1 | Underspecification | MEDIUM | T003, data-model | `present` for user name vs computer name cannot be told apart: the redaction report counts personal terms together | both use `report.personal > 0`; stated in data-model and T003 |
| C1 | Coverage | MEDIUM | US2 scenario 2 vs T012 | menu and shortcut entry points were not exercised | T012 adds CommandSource::Menu; the shortcut runs the same dispatcher path (MG-392) |
| C2 | Coverage | LOW | FR-008 | no task for replay | no stored format changes (plan Constitution Check); existing payload tests in the regex stay green |

Coverage: FR-001 T002-T005; FR-002 T003/T005; FR-003 T006; FR-004 T008/T010/T011; FR-005 T009/T010/T012; FR-006 T008/T009/T011;
FR-007 T012 (0 requests, Do not send default); FR-008 C2; FR-009 T005/T006/T011/T012. SC-001 T005; SC-002 T006; SC-003 T011;
SC-004 T011/T012 (P4, P5); SC-005 all tests.

Constitution: Qt-free core (T002 in mg_core), consent and no send from the dialog, keys only as a word, in-memory session
request, GUI split MG-1305-gui. No conflict. Requirements 9 FR + 5 SC, tasks 15, coverage 100%, critical 0.
