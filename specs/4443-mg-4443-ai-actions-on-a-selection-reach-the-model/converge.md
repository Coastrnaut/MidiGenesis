# Converge: Regenerate, Vary and Revise reach the connected model

State on 2026-12-23. "Written" means the code and its test exist and pass the compiler's syntax check. Nothing of the repair has been built or run; T017 and T018 are open.

| Item | Code | Test in `test_mg4443_actions_reach_the_model.cpp` | State |
|---|---|---|---|
| FR-001 | src/gui/ai_connection.cpp:555 | `actionsReachTheModel` (local model); `noSendWithoutConsentOrNetwork` (Claude, one request) | written; red before the repair |
| FR-002 | src/gui/ai_connection.cpp:555, src/gui/off_ui_thread.h | `oneRequestPerPress` (an edit meanwhile), `cancelStopsTheRest` (a real click) | written |
| FR-003 | src/gui/context_action_dialog.cpp:381, :278 | `oneRequestPerPress` | written |
| FR-004 | unchanged (contextual_actions.cpp, `judge`) | `oneRequestPerPress`; MG-4048, MG-4131, MG-4400 | written |
| FR-005 | src/gui/context_action_dialog.cpp:278, :309, :381 | `oneRequestPerPress` | written |
| FR-006 | src/gui/context_action_dialog.cpp:316, :266 | `cancelStopsTheRest`, `closingTheWindowAsks` | written |
| FR-007 | src/gui/context_action_dialog.cpp:386 | `oneActionAsks` | written |
| FR-008 | src/gui/context_action_dialog.cpp:325, :338 | `closingTheWindowAsks` | written |
| FR-009 | src/gui/mainwindow.cpp:3208, :3252 | `closingTheStudioAsks` | written |
| FR-010 | src/gui/context_action_dialog.cpp:381, src/gui/mainwindow.cpp:3208 | `closingTheWindowAsks`, `closingTheStudioAsks`, `unstoredAnswerKeepsItOpen` | written |
| FR-011 | unchanged: `route()` and the chain; the rights question comes with the integration branch | `noSendWithoutConsentOrNetwork` | written; MG-4036 to be looked at after the merge |
| FR-012 | unchanged | `noSendWithoutConsentOrNetwork` | written |
| FR-013 | src/gui/ai_connection.cpp:429, :471 | `composeWithAiKeepsItsRequest` | written |
| FR-014 | docs/guides/ai-composer.md, docs/guides/quickstart.md | read by a person | written |
| FR-015 | research.md, section 2 | read by a person | done |
| SC-001 | as FR-001 | `actionsReachTheModel` | before: Regenerate 0 of 1; Vary and Revise not reached in that run |
| SC-002 | as FR-003, FR-006 | `oneRequestPerPress`, `cancelStopsTheRest` | open until T017 |
| SC-003 | as FR-004, FR-010 | `closingTheWindowAsks`, `closingTheStudioAsks` | open until T017 |
| SC-004 | as FR-008, FR-009 | `closingTheWindowAsks`, `closingTheStudioAsks`, `standInClosesWithoutQuestion` | open until T017 |
| SC-005 | quickstart.md | each planted fault | open until T018 |

Not tested: a second press on Close while the request is being stopped (read in the code: no second question); a shutdown of the computer.

No further task: every requirement has code or is unchanged on purpose.
