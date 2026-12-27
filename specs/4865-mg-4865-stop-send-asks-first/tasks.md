# Tasks: The studio says what became of a stopped paid call

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/call-words.md, quickstart.md

**Tests**: asked for by the spec (SC-003). A task is ticked only from a build or test log.

## Phase 1: Setup

No setup: the test programs, the fake Claude Code and the Claude API stand-in exist.

## Phase 2: Foundational

- [ ] T001 Sentence about the request in the result of a send, "empty when it isn't known whether a request went out", in src/gui/ai_verb_transport.h

## Phase 3: User Story 1 - A stopped call is named (P1)

**Goal**: number, meaning and saved file of a stopped call are said and kept. **Independent test**: `stopKeepsTheCall` and `test_verb_reply_kept`.

- [ ] T002 [US1] Test the call number in the result and in the outcome record (US1.1, US1.3) in tests/gui/test_cli_send_preview.cpp
- [ ] T003 [P] [US1] Test the words in the AI panel and in the brief part, and the named file (US1.1, US1.2, Edge Cases) in tests/gui/test_verb_reply_kept.cpp
- [ ] T004 [US1] Write the sentence for a started call and name its saved stream (FR-001, FR-002) in src/gui/cli_verb_transport.cpp
- [ ] T005 [US1] Keep the call number in the outcome record, "kept also for a stopped send" (FR-004), and name the call in the window in src/gui/cli_send_preview.cpp
- [ ] T006 [US1] Show the sentence before "nothing will be resent" (FR-003) in src/gui/ai_verb_panel.cpp and src/gui/brief_editor.cpp

## Phase 4: User Story 3 - A cancelled Claude API request isn't called unsent (P1)

**Goal**: such a request is said to have gone out. **Independent test**: `cancelledApiRequestSaysItWent`.

- [ ] T007 [P] [US3] Test a cancelled Claude API request (US3.1) in tests/gui/test_verb_api_route_follows_limits.cpp
- [ ] T008 [P] [US3] Write the sentence with the record's name (FR-002) in src/gui/api_verb_transport.cpp

## Phase 5: User Story 2 - An unsent request is said to be unsent (P2)

**Goal**: a window closed before Send says so. **Independent test**: `closedBeforeSendSaysSo`.

- [ ] T009 [US2] Test the window closed before Send (US2.1) in tests/gui/test_cli_send_preview.cpp
- [ ] T010 [US2] Write that sentence (FR-002) in src/gui/cli_verb_transport.cpp
- [ ] T014 [US2] Test an unsent repair after a paid Write (US2.2) in tests/gui/test_verb_reply_kept.cpp

## Phase 6: Polish

- [ ] T011 Build `mg_studio_tests` and `mg_core_tests`, and run the tests of specs/4865-mg-4865-stop-send-asks-first/quickstart.md offscreen
- [ ] T012 Run each planted fault of specs/4865-mg-4865-stop-send-asks-first/quickstart.md and see its named test turn red (SC-003); the patch files stay outside the repository
- [ ] T013 Check that no consent wording and no text shown before Send changed (FR-005) in src/gui

## Dependencies

T001 comes first. T002 and T009 share a file, as do T004 and T010. T003, T007 and T008 can be done side by side. T011 needs all of them;
T012 and T013 need T011.

## Strategy

User Story 1 with T001 is useful by itself; the other two add words for requests that didn't go to Claude Code.
