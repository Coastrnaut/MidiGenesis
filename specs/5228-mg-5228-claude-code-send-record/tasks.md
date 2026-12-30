# Tasks: No request without a record of its end

**Input**: Design documents from `/specs/5228-mg-5228-claude-code-send-record/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/records-and-words.md

**Tests**: asked for (test first). A box is ticked only from a reviewer's report or a test log.

**Format**: `[ID] [P?] [Story?] Description with file path`

## Phase 1: Setup

- [ ] T001 Register the slots of `test_mg5228_send_records` as `backlog.mg_5228.<name>` in tests/qt/CMakeLists.txt, and the two new cases of the route test where its other cases are registered

## Phase 2: Foundational

None: the two stories touch different routes.

## Phase 3: User Story 1 - A lost end of a Claude API call is said and holds the next send (P1)

**Goal**: no paid request after a record that couldn't be closed. **Independent test**: `kept_closing_line`.

- [ ] T002 [US1] Cases `kept_closing_line` and `kept_line_of_a_lost_record` in tests/ai/budget/api_verb_route_check.cpp
- [ ] T003 [US1] Tests `apiLostRecordIsSaidAndHolds` and `openingSavesTheKeptLine` in tests/gui/test_mg5228_send_records.cpp
- [ ] T004 [US1] Kept lines ("kept, then saved (once) or let go"), `callRecordLost`, `keptRecordProblem`, `saveKeptRecordLines`, and the refusal in include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp
- [ ] T005 [US1] The look before the questions and the word beside the answer in src/gui/api_verb_transport.cpp
- [ ] T006 [US1] Save what is kept at the opening of a song (a window that writes) and at the close in src/gui/mainwindow.cpp

## Phase 4: User Story 2 - A Claude Code call that was cut off is named (P1)

**Goal**: each started call has a record. **Independent test**: `killedCallIsNamedOnce`.

- [ ] T007 [US2] Tests `killedCallIsNamedOnce`, `readOnlyWindowMakesNoPromise`, `startNotSavedStartsNothing`, `endedCallsAreNotNamed`, `notStartedIsMarked`, `runningCallIsNotNamed`, `newSongCallIsNamed` in tests/gui/test_mg5228_send_records.cpp
- [ ] T008 [US2] Start record (schema `mg.studio_cli_start/1`, events `start`, `not_started`, `told`), the lock per call and `start_id` in src/qt/cli_studio_route.cpp
- [ ] T009 [US2] `openCliCalls` ("no `not_started`, no `told` and no call record with its `start_id` exists, and its lock is free"), `cliCallsTold` and the notice's text in include/midigenesis/qt/cli_studio_route.h and src/qt/cli_studio_route.cpp
- [ ] T010 [US2] `verbCliFolder` and `saveKeptCliRecord` in src/gui/ai_connection.h, src/gui/ai_connection.cpp, src/gui/ai_connection_wiring.h, src/gui/ai_connection_wiring.cpp; the notice at the opening in src/gui/mainwindow.h and src/gui/mainwindow.cpp

## Phase 5: Polish

- [ ] T011 [P] The new file and what a person sees in docs/guides/privacy-security.md and docs/guides/ai-composer.md
- [ ] T012 Build, then `ctest -R "mg_5228|api_verb_route|claude_cli_studio_route|mg_4803|mg_5284|safe_questions"` and the area tests on the merged tree; the log is named here

## Dependencies

- T001 first; T002 and T003 before T004 to T006; T007 before T008 to T010; T012 last.
- Story 1 and story 2 can go side by side but for src/gui/mainwindow.cpp. T011 any time.

## Implementation strategy

Story 1 first: it stops spending. Story 2 is a second, separate gain.
