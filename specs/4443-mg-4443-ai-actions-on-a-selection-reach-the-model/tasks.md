# Tasks: Regenerate, Vary and Revise reach the connected model

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/action-window.md](contracts/action-window.md)

**Tests**: first, on the person's way. A test counts as proven when its planted fault made it fail. Tasks that need a build or a run stay open until it was done; the result stands beside the tick.

## Phase 1: The proof

- [x] T001 Write `actionsReachTheModel` and the controls `sameWayWithoutTheThread` and `composeReachesTheModel` in tests/gui/test_mg4443_actions_reach_the_model.cpp and register them in tests/qt/CMakeLists.txt
- [x] T002 Build the test program on the code before the repair and run the three tests: the first red with `net.ui_thread`, the controls green. Result at 9914250bfe: Regenerate red, "failed (net.ui_thread)", 0 requests (the test stopped there, so Vary and Revise were not reached with the thread named); both controls green

## Phase 2: Foundation

- [x] T002a Let actionsReachTheModel go on to Vary and Revise when an earlier action is red, in tests/gui/test_mg4443_actions_reach_the_model.cpp, so that a red run names all three
- [x] T003 [P] Give `runOffUiThread` the events that are handled meanwhile, default as today, in src/gui/off_ui_thread.h
- [x] T004 [P] Add `ContextProviderCall::onRequest` as the last member, and the code `ctx.cancelled`, in include/midigenesis/orchestration/contextual_actions.h
- [x] T005 Move the hooks of the stand-ins that touch the song file to the window's thread in tests/gui/test_mg4400_earlier_answers_listed.cpp and tests/gui/test_mg4048_vary_keeps_paid.cpp

## Phase 3: User Story 1 - The action reaches the connected model (P1)

**Goal**: a press of Create candidate sends. **Independent test**: `actionsReachTheModel`.

- [x] T006 [US1] Send each request of `contextReply` on a worker in src/gui/ai_connection.cpp
- [x] T007 [US1] Give the actions and "Compose with AI" one turn at a time on the shared chain in src/gui/ai_connection.h and src/gui/ai_connection.cpp

## Phase 4: User Story 2 - Progress and Cancel (P1)

**Goal**: the person sees what is asked and can stop it. **Independent test**: the tests of T008.

- [x] T008 [US2] Write `oneRequestPerPress`, `cancelStopsTheRest`, `oneActionAsks` and `composeWithAiKeepsItsRequest` in tests/gui/test_mg4443_actions_reach_the_model.cpp and register them in tests/qt/CMakeLists.txt
- [x] T009 [US2] Progress row, Cancel, controls off, one asking window, words after Cancel in src/gui/context_action_dialog.h and src/gui/context_action_dialog.cpp

## Phase 5: User Story 3 - Closing doesn't lose a paid answer (P1)

**Goal**: closing asks, and what has arrived is stored. **Independent test**: the tests of T010.

- [x] T010 [US3] Write `closingTheWindowAsks`, `closingTheStudioAsks`, `standInClosesWithoutQuestion` and `unstoredAnswerKeepsItOpen` in tests/gui/test_mg4443_actions_reach_the_model.cpp and register them in tests/qt/CMakeLists.txt
- [x] T011 [US3] Ask in `reject()`, stop, and close when the action has ended in src/gui/context_action_dialog.cpp
- [x] T012 [US3] Count a running action in `mayStopSessionRequest` in src/gui/mainwindow.cpp and src/gui/mainwindow.h

## Phase 6: User Story 4 - What is asked and removed before a send stays (P1)

**Goal**: consent and the network rules act before each send. **Independent test**: the test of T013.

- [x] T013 [US4] Write `noSendWithoutConsentOrNetwork` (No at the consent question; Offline between two alternatives) in tests/gui/test_mg4443_actions_reach_the_model.cpp and register it in tests/qt/CMakeLists.txt

## Phase 7: Finish

- [x] T014 [P] Describe progress, Cancel and closing in docs/guides/ai-composer.md and docs/guides/quickstart.md, and list the new controls in tools/repo_check/data/ux/capability-map.md
- [x] T015 Write one planted fault per rule as a patch outside the repository, and check that each applies and compiles. Result: 12 patches, each applies and passes the syntax check
- [x] T016 Check the syntax of every changed source file. Result: no error (compiler, syntax only; not built)
- [x] T017 Build `mg_studio_tests` and run the tests named in quickstart.md: all green. Result at fae0870008: green, with test_context_ai_actions, test_ai_connection_e2e, test_unsaved_answer_kept and test_send_rights_routes; two cases of the new test had to be corrected first (it counted answers in Approvals before the action had ended; its stand-in called itself Claude), the repair itself not. The core cases of MG-4048 and MG-4400 ran in a program built before this merge
- [x] T018 Apply each planted fault, build, and note the test that failed. Result at fae0870008: 12 of 12 caught, each by the test named in quickstart.md

## Dependencies

T001 and T002 come first: if T002 is green the feature stops. T003 to T005 before T006. T006 before Phases 4 to 6. T009 before T011, T011 before T012. T017 and T018 last.

## Parallel work

T003 and T004 touch different files. T014 can be written beside the code.

## Implementation strategy

US1 alone makes the actions work, but without US2 the person can't stop a request, so the first step to ship is US1 with US2.
