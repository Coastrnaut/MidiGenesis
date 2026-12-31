# Tasks: Another account or key asks before it pays

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/account-question.md](contracts/account-question.md)

**Tests**: first, with invented keys and a stand-in adapter. Test names: `backlog.mg5429.*` in `tests/qt/CMakeLists.txt`.

## Phase 1: Setup

- [ ] T001 Register the tests `backlog.mg5429.*` in `tests/qt/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Test in `tests/core_standalone/api_verb_route_check.cpp`: the mark recognises the same account, another name, another key and an unreadable account, and holds neither key nor name (FR-003, FR-005)
- [ ] T003 `ShownAccount`, `shownAccount()`, `sameAccount()` in `include/midigenesis/ai/keyfile.h` and `src/ai/keys/keyfile.cpp`; `src/ai/api_verb_route.cpp` uses the same salt and sum (FR-007)
- [ ] T004 `AccountInUse` in `src/gui/account_in_use.h`; `ModelManager::accountInUse()` and the question box in `src/gui/panels.h` and `src/gui/panels.cpp` (FR-002, FR-007)

## Phase 3: User Story 1 - plan and generation (P1)

**Independent test**: approve with one account, change it, reopen the song, press Start generation.

- [ ] T005 [US1] Tests `planAsksForAnotherAccount` and `startGenerationAsksForAnotherAccount` in `tests/gui/test_mg5429_other_account.cpp`: No, Yes, same account, older approval, change during the question (FR-001 to FR-006)
- [ ] T006 [US1] The approval keeps the mark (optional text `asks.account`) in `include/midigenesis/orchestration/llm_song_plan.h` and `src/orchestration/llm_song_plan.cpp`; test in `tests/core_standalone/llm_song_plan_check.cpp`
- [ ] T007 [US1] `namedNow()` in `src/gui/ai_connection.cpp` gives the account; the plan request, Approve and Start generation in `src/gui/ai_song_flow.h` and `src/gui/ai_song_flow.cpp` name it, ask, and compare before each request

## Phase 4: User Story 2 - Session tab (P1)

**Independent test**: switch the account before a start, during a run and before a resume.

- [ ] T008 [US2] Tests `sessionAsksForAnotherAccount`, `runStopsAtAnotherAccount` and `resumeAsksForAnotherAccount` in `tests/gui/test_mg5429_other_account.cpp`
- [ ] T009 [US2] `src/gui/composer_session.h` and `src/gui/composer_session.cpp`: name, ask at start and resume, compare before each request, stop the run, keep the mark (optional text `account`) in the run's record; `src/gui/mainwindow.cpp` gives the account

## Phase 5: User Story 3 - region actions (P1)

**Independent test**: open the window, switch the account, press Create.

- [ ] T010 [US3] Test `regionActionAsksForAnotherAccount` in `tests/gui/test_mg5429_other_account.cpp`
- [ ] T011 [US3] `bindContextActions()` and `contextReply()` in `src/gui/ai_connection.h` and `src/gui/ai_connection.cpp`

## Phase 6: Polish

- [ ] T012 Tests that change the account between two presses answer the question: `tests/support/studio_accounts.h`, `tests/gui/test_mg4286_every_page_account.cpp`, `tests/gui/test_mg4281_create_account.cpp` and any other that a build shows
- [ ] T013 Build, run `backlog.mg5429.*`, the area tests and the tests of MG-4337, 4844, 4281, 4286, 4287, 4735 and 4765
- [ ] T014 One outside reading (money, consent) and the owner's yes to words 621 to 625

## Dependencies

T001 to T004 come first. US1, US2 and US3 need T004; US2 needs T007 for runs that Start generation begins. US3 is independent of US2. Nothing is
marked parallel: the stories share `ai_connection.cpp` and the test file.

## Strategy

US1 alone closes the largest bill (up to 32 requests); then US2, then US3.

## Mends after the outside reading (reads-low-31.md, 2026-12-31)

- [ ] T015 Region window: names the account after a Yes (regionWindowNamesTheAccountThatPays) and asks before the record (regionQuestionComesBeforeTheRecord)
- [ ] T016 The adapter checks the key that it sends, `StructuredRequest::keyCheck` (onlyTheComparedKeyIsSent, keyCheckSeesTheSentKey, localFailureOffersClaudeOnce)
- [ ] T017 Coming back isn't a Yes (comingBackIsNoYes)
- [ ] T018 An earlier account that the studio still knows is named (startGenerationAsksForAnotherAccount, approvalOfAnUnknownAccount)
- [ ] T019 A Yes outlives a failed start; a stopped repair is told in words (yesOutlivesAFailedStart, repairIsNotPaidByAnotherAccount)
- [ ] T020 Tests for Approve and Retry (approveAsksForAnotherAccount, retryAsksForAnotherAccount)
