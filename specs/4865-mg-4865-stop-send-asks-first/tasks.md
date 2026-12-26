# Tasks: Closing the window during a Claude Code send asks first

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/closing-question.md, quickstart.md

**Tests**: asked for by the feature. A task is ticked only from a build or test log.

## Phase 1: Setup

No setup: the test programs and the fake Claude Code exist.

## Phase 2: Foundational

- [ ] T001 Add the sentence about the call to the result of a send in src/gui/ai_verb_transport.h

## Phase 3: User Story 1 - The person decides about a running send (P1)

**Goal**: only "Stop the request and close" stops a send. **Independent test**: the closing cases of `test_cli_send_preview`.

- [ ] T002 [US1] Answer the question with Enter, Escape and Keep, then with Stop (US1.1 to US1.3, FR-001, FR-002) in tests/gui/test_cli_send_preview.cpp
- [ ] T003 [US1] Test that the question goes when the send ends by itself (US1.4, FR-003) in tests/gui/test_cli_send_preview.cpp
- [ ] T004 [US1] Ask at closing, repeat the stop until the send has ended, then close (FR-001 to FR-003) in src/gui/cli_send_preview.cpp and src/gui/cli_send_preview.h
- [ ] T005 [P] [US1] Add the row of the new question to the list of MG-4864 in tests/gui/test_safe_questions.cpp

## Phase 4: User Story 2 - The studio says what became of the call (P1)

**Goal**: every message about a cancelled request says whether it had gone out. **Independent test**: `test_verb_reply_kept` and the two transport cases.

- [ ] T006 [US2] Test the call number, the named file, the unsent window and the outcome record (US2.1 to US2.3, FR-004 to FR-006) in tests/gui/test_cli_send_preview.cpp and tests/gui/test_verb_reply_kept.cpp
- [ ] T007 [P] [US2] Test a cancelled Claude API request (US2.4, FR-005) in tests/gui/test_verb_api_route_follows_limits.cpp
- [ ] T008 [P] [US2] Say what became of the request (FR-004, FR-005) in src/gui/cli_verb_transport.cpp and src/gui/api_verb_transport.cpp
- [ ] T009 [US2] Show the sentence before "nothing will be resent" (FR-005) in src/gui/ai_verb_panel.cpp and src/gui/brief_editor.cpp

## Phase 5: Polish

- [ ] T010 Build `mg_studio_tests` and `mg_core_tests`, and run the tests of specs/4865-mg-4865-stop-send-asks-first/quickstart.md offscreen
- [ ] T011 Run each planted fault of specs/4865-mg-4865-stop-send-asks-first/quickstart.md and see its named test turn red (SC-004); the patch files stay outside the repository
- [ ] T012 Check that no consent wording and no text shown before Send changed (FR-007) in src/gui

## Dependencies

T001 comes first. T002 and T003 share a file with T006 and are done in order. T005, T007 and T008 can be done side by side. T010 needs all of
them; T011 and T012 need T010.

## Strategy

User Story 1 with T001 is useful by itself; User Story 2 adds the words.
