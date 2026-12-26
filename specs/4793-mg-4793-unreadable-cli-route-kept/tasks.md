# Tasks: Claude Code stays off while its settings file cannot be read

**Input**: Design documents from `specs/4793-mg-4793-unreadable-cli-route-kept/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli-route-refusals.md

**Tests**: required. Each guarded rule has a plant (quickstart.md) that must turn the named test red.

**Rules for every task**: only the stand-in for the claude program is started; every file lies in the test's own temporary folder;
visible texts are T1 to T7 only; the file's format does not change.

## Phase 1: Setup

- [ ] T001 List every writer of `cli-route.json` in research.md R1

## Phase 2: Foundational (blocks every story)

- [ ] T002 Read the file into a separate value with the reasons of data-model.md, and keep the reason, in include/midigenesis/qt/cli_studio_route.h and src/qt/cli_studio_route.cpp (a missing guard value is unreadable; only a stored "not withdrawn" counts)

## Phase 3: User Story 1 - the call cap survives (P1)

**Goal**: every writing action is refused and the bytes stay. **Independent Test**: `refusedAndKept`, `aUsedUpCapStillHolds`

- [ ] T003 [US1] Write `refusedAndKept` (12 rows), `cannotBeOpened`, `aUsedUpCapStillHolds`, `applyAfterARepairAsksAgain`, `renamedFileStartsNew`, `aConsentWithoutItsAnswerDoesNotCount` and `readableFilesAreUnchanged` in tests/qt/test_claude_cli_settings_unreadable.cpp
- [ ] T004 [US1] Read the file again before `choose`, `setSettings`, `recordConsent` and `withdrawAllConsent`, and refuse, in src/qt/cli_studio_route.cpp
- [ ] T005 [US1] Refuse `prepare` and `send` with the reason in src/qt/cli_studio_route.cpp

## Phase 4: User Story 2 - told, and no other AI takes over (P1)

**Goal**: the person sees the reason. **Independent Test**: `theWindowNamesTheFile`

- [ ] T006 [US2] Write `chosenOrUnknown` in tests/qt/test_claude_cli_settings_unreadable.cpp, and `theWindowNamesTheFile` and `nothingIsSaidWithoutAProblem` in tests/gui/test_mg4793_unreadable_cli_route.cpp
- [ ] T007 [US2] Post the reason as a notification at the start in src/gui/ai_connection_wiring.cpp
- [ ] T008 [US2] Show the reason in src/gui/cli_route_settings_panel.cpp, src/gui/studio_shell.cpp (Create) and src/gui/factory_ask_view.cpp (song batch)
- [ ] T009 [US2] Use `chosenOrUnknown()` for the AI panel's route in src/gui/cli_verb_transport.cpp

## Phase 5: User Story 3 - another program writes the file (P2)

**Goal**: nothing is written over, nothing starts uncounted. **Independent Test**: `writtenByANewerProgramMeanwhile`

- [ ] T010 [US3] Write `writtenByANewerProgramMeanwhile` in tests/qt/test_claude_cli_settings_unreadable.cpp
- [ ] T011 [US3] Look at the file in `save()` just before writing, and refuse the start with the reason, in src/qt/cli_studio_route.cpp

## Phase 6: Repairs after the outside judge (2026-12-25)

- [ ] T015 [US3] Read the file again at Send and right before the start, count from the higher number, and refuse another model than the preview's, in src/qt/cli_studio_route.cpp; tests `aRepairedFileCountsInTheOpenWindow`, `theCountNeverGoesDown`, `unreadableBetweenSendAndStart`, `anotherModelThanThePreview` in tests/qt/test_claude_cli_settings_unreadable.cpp
- [ ] T016 [US1] Refuse a file without its cap, count, proof run, pause limit or on/off value, by name, in src/qt/cli_studio_route.cpp
- [ ] T017 [US2] Trust "off" only in a file of this version (src/qt/cli_studio_route.cpp) and ask at the local model offer (src/gui/ai_connection.cpp); test `unknownClaudeCodeAsked` in tests/gui/test_local_offer_asks_first.cpp
- [ ] T018 [US2] Test the refusals of Create and of a song batch in tests/gui/test_mg4793_unreadable_cli_route.cpp

## Phase 7: Polish

- [ ] T012 Build and run the tests of quickstart.md; keep the log
- [ ] T013 Run the plants P1 to P13 of quickstart.md red, each one alone, and take them back; keep the logs
- [ ] T014 The owner says yes to T1 to T7 (spec.md, Owner texts)

## Dependencies

T001 and T002 come first. US2 and US3 need T004. T012 and T013 come last. T014 waits for the owner.

**Parallel**: the window tasks T007 to T009 touch different files; the route tasks share one file.

**Implementation strategy**: US1 alone stops the loss of the cap; US2 tells the person; US3 closes the gap with a second program.
