# Converge: Regenerate, Vary and Revise reach the connected model

State on 2026-12-23, after the merge of main 336579c95f. "Passes" means built and run at fae0870008 on Windows, and red with its planted fault (quickstart.md). MOCK servers and stand-ins only; no real model was asked.

| Item | Code | Test in `test_mg4443_actions_reach_the_model.cpp` | State |
|---|---|---|---|
| FR-001 | src/gui/ai_connection.cpp:565 | `actionsReachTheModel` (local model); `noSendWithoutConsentOrNetwork` (Claude, one request) | passes; red before the repair |
| FR-002 | src/gui/ai_connection.cpp:565, src/gui/off_ui_thread.h | `oneRequestPerPress` (an edit meanwhile), `cancelStopsTheRest` (a real click) | passes |
| FR-003 | src/gui/context_action_dialog.cpp:426, :284 | `oneRequestPerPress` | passes |
| FR-004 | unchanged (contextual_actions.cpp, `judge`) | `oneRequestPerPress`; MG-4048, MG-4131, MG-4400 | passes |
| FR-005 | src/gui/context_action_dialog.cpp:284, :315, :426 | `oneRequestPerPress` | passes |
| FR-006 | src/gui/context_action_dialog.cpp:322 | `cancelStopsTheRest`, `closingTheWindowAsks` | passes |
| FR-007 | src/gui/context_action_dialog.cpp:431 | `oneActionAsks` | passes |
| FR-008 | src/gui/context_action_dialog.cpp:331, :344 | `closingTheWindowAsks` | passes |
| FR-009 | src/gui/mainwindow.cpp:3413, :3457 | `closingTheStudioAsks` | passes |
| FR-010 | src/gui/context_action_dialog.cpp:455, src/gui/mainwindow.cpp:3413 | `closingTheWindowAsks`, `closingTheStudioAsks`, `unstoredAnswerKeepsItOpen` | passes |
| FR-011 | unchanged: `route()` and the chain; the rights question (MG-4036) comes before the first request, src/gui/context_action_dialog.cpp:435, and the song's origin goes with each one, src/gui/ai_connection.cpp:559 | `noSendWithoutConsentOrNetwork`; `test_send_rights_routes` for the question | passes; no planted fault of its own |
| FR-012 | unchanged | `noSendWithoutConsentOrNetwork` | passes; no planted fault of its own |
| FR-013 | src/gui/ai_connection.cpp:433, :480 | `composeWithAiKeepsItsRequest` | passes |
| FR-014 | docs/guides/ai-composer.md, docs/guides/quickstart.md | read by a person | written |
| FR-015 | research.md, section 2 | read by a person | done |
| SC-001 | as FR-001 | `actionsReachTheModel` | before: 0 of 3 reach the model; now 3 of 3 |
| SC-002 | as FR-003, FR-006 | `oneRequestPerPress`, `cancelStopsTheRest` | passes |
| SC-003 | as FR-004, FR-010 | `closingTheWindowAsks`, `closingTheStudioAsks` | passes |
| SC-004 | as FR-008, FR-009 | `closingTheWindowAsks`, `closingTheStudioAsks`, `standInClosesWithoutQuestion` | passes |
| SC-005 | quickstart.md | each planted fault | 12 of 12 caught |

Not tested: a second press on Close while the request is being stopped (read in the code: no second question); a shutdown of the computer.

No further task: every requirement has code or is unchanged on purpose.
