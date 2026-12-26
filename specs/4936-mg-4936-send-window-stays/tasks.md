# Tasks: The Claude Code send window stays until the send has ended

**Input**: Design documents from `specs/4936-mg-4936-send-window-stays/`

**Tests**: asked for by the spec (SC-004). A task is ticked only from a build or test log.

## Phase 1: Setup

- [ ] T001 Read the shared state of the window and its thread in src/gui/cli_send_preview.cpp and the stop of MG-4805 in src/qt/cli_studio_route.cpp

## Phase 2: Foundational

- [ ] T002 The window alone holds the threads of the send and of the usage reading, and each thread owns copies of what it uses except the route, in src/gui/cli_send_preview.h and src/gui/cli_send_preview.cpp (FR-005)
- [ ] T003 Shared outcome, "empty until the send has ended; filled also when the window is destroyed during a send", in src/gui/cli_send_preview.h and src/gui/cli_send_preview.cpp (FR-006)

## Phase 3: User Story 1 - Only Stop ends a running send (P1)

**Goal**: Escape and the close button only name Stop, and Stop holds from the press of Send on.

**Independent Test**: `test_cli_send_preview` with a slow stand-in.

- [ ] T004 [US1] Tests `aRunningSendKeepsTheWindow`, `slowSendKeepsItsReply` and `stopKeepsTheCall` in tests/gui/test_cli_send_preview.cpp (US1.1, US1.2, US1.3)
- [ ] T005 [US1] Test `earlyStopStartsNothing` in tests/gui/test_cli_send_preview.cpp: Stop before the start, 0 starts, 0 counted calls, then a second send that isn't affected (US1.4, US1.5)
- [ ] T006 [US1] The sentence for Escape and the close button, and the one after Stop, in src/gui/cli_send_preview.cpp (FR-001, FR-002)
- [ ] T007 [US1] Remembered Stop, "cleared by the next press of Send and by the end of the send", looked at right before the call is counted, in src/qt/cli_studio_route.cpp and include/midigenesis/qt/cli_studio_route.h (FR-003, FR-004, FR-008)
- [ ] T008 [US1] A Stop before the start is a cancelled result that says so, in src/gui/cli_verb_transport.cpp (FR-003)
- [ ] T018 [US1] Test `cancelDuringTheStartWritesNothing` in tests/qt/test_claude_cli_invoker.cpp, and the look right before the text is handed over in src/qt/claude_cli.cpp (US1.7, FR-003)
- [ ] T019 [US1] Test `stopDuringAProviderRefusalIsAStop` in tests/qt/test_claude_cli_studio_route.cpp (US1.8, FR-003)

## Phase 4: User Story 2 - A window that goes away loses nothing (P1)

**Goal**: a window destroyed during a send neither ends the program nor hides the call.

**Independent Test**: `destroyedWindowKeepsTheCall`.

- [ ] T009 [US2] Test `destroyedWindowKeepsTheCall` in tests/gui/test_cli_send_preview.cpp (US2.1, US2.2)
- [ ] T010 [US2] The window that is destroyed stops the send, waits for its end and keeps its outcome, in src/gui/cli_send_preview.cpp (FR-010)
- [ ] T011 [US2] The window isn't on the stack, and the result is read from the shared outcome, in src/gui/cli_verb_transport.h and src/gui/cli_verb_transport.cpp (FR-005, FR-006)

## Phase 5: User Story 3 - Closing the studio asks first (P2)

**Goal**: closing the studio during a send asks the question of the other AI windows.

**Independent Test**: `closeStudioDuringASend`.

- [ ] T012 [US3] Tests `closeStudioDuringASend` (also told to close again: no second question) and `answerDuringTheClosingQuestion` in tests/gui/test_safe_questions.cpp (US3.1, US3.2, US3.3, Edge Cases)
- [ ] T013 [US3] The closing question also looks for a running send, and the studio closes when the send has ended, in src/gui/mainwindow.h and src/gui/mainwindow.cpp (FR-007)
- [ ] T017 [US3] The send window belongs to the asking window (FR-007, US3.4) in src/gui/ai_verb_transport.h, src/gui/cli_verb_transport.h, src/gui/cli_verb_transport.cpp, src/gui/ai_verb_panel.cpp and src/gui/brief_editor.cpp, with tests in tests/gui/test_cli_send_preview.cpp and tests/gui/test_safe_questions.cpp

## Phase 6: Polish & Cross-Cutting Concerns

- [ ] T014 Release build of the touched targets, with the log named in the final report
- [ ] T015 Test run of `cli_send_preview|safe_questions|claude_cli_studio_route|claude_cli_invoker|verb_reply_kept`, with the log named in the final report; the consent and preview texts are unchanged (FR-009)
- [ ] T016 Planted faults outside the repository, one per row of specs/4936-mg-4936-send-window-stays/quickstart.md, each seen red (SC-004)

## Dependencies & Execution Order

- T001, then T002 and T003, then the stories. US1 and US2 share src/gui/cli_send_preview.cpp, so they run one after the other. US3 needs T002.
- T014 to T016 come last, in this order.

## Parallel Example

- T007 (route) and T013 (main window) touch different files and can run side by side.

## Implementation Strategy

US1 is the smallest useful part. US2 belongs in the same delivery, since the program can end there.
