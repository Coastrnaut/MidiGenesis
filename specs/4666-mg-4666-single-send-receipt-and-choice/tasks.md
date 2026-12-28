# Tasks: The person decides about a Claude API request with no known outcome (MG-4666)

**Input**: Design documents from `specs/4666-mg-4666-single-send-receipt-and-choice/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/choice.md; MG-4803 is in the branch this starts from

**Tests**: asked for by the spec; each is written before the code it checks and seen red first. A box is ticked from a test log or a reviewer's written report, with its name.

## Phase 1: Setup

- [ ] T001 Merge the integration tip that holds MG-4803; compare the code places of plan.md ("Background facts") with it and correct them there

## Phase 2: Foundational (the record)

- [ ] T002 Tests in `tests/ai/budget/api_verb_route_check.cpp`: every row of data-model.md "State of a request" (listed, named at opening, ask again with its reason, close); a decided request's amount isn't counted as unlisted; an amount that no line lists stays counted
- [ ] T003 In `src/ai/api_verb_route.cpp`: `decision` is a known event; a call with a `decision` line or named by `resend_of` of an open line is no longer in `openCallsOf`; adapt the two places of the mark "sent again by you" in `tests/ai/budget/api_verb_route_check.cpp`
- [ ] T004 In `include/midigenesis/ai/api_verb_route.h` and `src/ai/api_verb_route.cpp`: `uncertainCallsOf`, with the state of a reservation taken from the function that the notice uses too

## Phase 3: User Story 1 - Close the record of a request (P1)

**Goal**: the person ends the notice of one request for good; the money stays as it is.

**Independent test**: open, "Decide…", close, open again: no notice; the journals are byte for byte the same.

- [ ] T005 [US1] Tests in `tests/ai/budget/api_verb_route_check.cpp`: `closeCallRecord` writes exactly the fields of data-model.md; answered, decided or asked again meanwhile: `route.api.decision_not_open` and no line; file not writable: `route.api.record_unwritable`; both journals byte for byte the same
- [ ] T006 [US1] New test program `tests/gui/test_uncertain_request_choice.cpp` with its registration in `tests/qt/CMakeLists.txt` (offscreen, scripted provider): first user path of the spec with KILL and NOT; Enter and Esc in the notice, the list and the question
- [ ] T007 [US1] `closeCallRecord` in `src/ai/api_verb_route.cpp`: condition checked under the file's lock
- [ ] T008 [US1] The list `src/gui/uncertain_requests_window.h`, `src/gui/uncertain_requests_window.cpp`: columns, states, buttons, texts of contracts/choice.md; keyboard and accessible names; read again after each decision
- [ ] T009 [US1] "Decide…" in the notice (`src/gui/api_verb_transport.cpp`, `src/gui/mainwindow.cpp`) and Tools > "Requests with no known outcome…" (`src/gui/mainwindow.cpp`)

## Phase 4: User Story 2 - Ask again (P1)

**Goal**: one new request, linked to the old one, only after the person's yes and Send.

**Independent test**: ask again, write the wish, send: one request with `resend_of`; the old one is no longer listed; both amounts count.

- [ ] T010 [US2] Tests in `tests/gui/test_uncertain_request_choice.cpp`: second user path with KILL and NOT; nothing sent before Send; "Don't ask again", another song and another provider; cost limit too small: refused, old one still listed; closed in another window meanwhile: refused; read-only song
- [ ] T011 [US2] `setAskAgain(id, key)` for one send in `src/gui/ai_verb_transport.h`, `src/gui/api_verb_transport.h`, `src/gui/api_verb_transport.cpp`: `route_->resend(...)` instead of `send(...)`, after the same rights, privacy and consent checks
- [ ] T012 [US2] `askAgainFor` with its line and button in `src/gui/ai_verb_panel.h`, `src/gui/ai_verb_panel.cpp`; the list's "Ask again…" with its question leads there

## Phase 5: User Story 3 - A request that just ended with no known outcome (P2)

**Goal**: the person learns at once that it may have been charged.

**Independent test**: broken connection after the send: sentence and "Decide…"; a rate limit: neither.

- [ ] T013 [US3] Tests: closed requests in the resend check in `tests/ai/budget/api_verb_route_check.cpp` (failed and cancelled with a held amount pass; answered, booked and decided ones are refused); the sentence for broken connection, server error and Cancel in `tests/gui/test_uncertain_request_choice.cpp`
- [ ] T014 [US3] `resendRefusal` lets these pass, and `SendOutcome` says `unknownOutcome` (`include/midigenesis/ai/api_verb_route.h`, `src/ai/api_verb_route.cpp`)
- [ ] T015 [US3] The sentence and the link in `src/gui/ai_verb_panel.cpp`, through `src/gui/api_verb_transport.cpp`

## Phase 6: Polish

- [ ] T016 The guide `docs/guides/ai-composer.md`: both parts "Interrupted work" and the table row of the AI verbs; `docs/guides/privacy-security.md` where it names the notice's button
- [ ] T017 Planted faults A to G of the spec as patches outside the repository, each checked to apply; run only after the yes that the rules ask for, red and green noted
- [ ] T018 Build and run: the tests of quickstart.md, the areas `tests/ai`, `tests/gui` and `tests/qt`, product guards; the log's path in the report
- [ ] T019 Generated lists (UI inventory, interface index, test audit) in a separate last commit; convergence by another agent on that commit

## Dependencies & Execution Order

- T001 before everything. T002 before T003 and T004. Phase 2 before the stories.
- US1 first (T005, T006 before T007 to T009). US2 needs the list of US1. US3 needs the list too, and T014 for asking again after a closed request.
- One builder: most tasks touch the same files, so nothing is marked parallel.

## Implementation Strategy

US1 alone is already useful: the notice can be ended. US1 and US2 are the feature's core (AC-2). US3 is the part to move out if the three hours aren't enough.

## How to go on (2026-12-27)

Nothing is built. The spec was read from outside (judge-4666-spec.md, against main 69ac74aed6); its eight findings are not worked in yet:

1. F1: an answer counts as arrived when the call has an `answer` line or its closing line holds a fingerprint (MG-5231); FR-001 must not depend on how
   the amount was booked, because MG-5240 books a server error at its reserve. Order of the joins: MG-5240, MG-5231, MG-4803, then this.
2. F2: a stop between the reservation and the open line leaves an amount that no line names. It stays counted, so it errs on the safe side. Name it in the
   edge cases, give it an id of its own, and add a test row.
3. F3: "Out of scope" needs a row: requests of the AI verbs through Claude Code get no choice here.
4. F5: MG-4558 is pending, not done. F6: scenarios without a When (US1 3 and 5, US2 3, US3 1 to 3); test rows for FR-003 and FR-013.
5. F8: this window's own running request isn't in the list; the time of a decision line is never before the last line's.
6. F4 and F7 are the lead's: the acceptance in the ledger, and which route MG-5228 covers.
