# Tasks: Files that guard money or an approval are never guessed

**Input**: Design documents from `specs/4833-mg-4833-guard-files/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/guard-file.md

**Tests**: required. Each guarded rule has a plant (quickstart.md) that must turn the named test red.

**Rules for every task**: no provider is contacted; every file lies in the test's own temporary folder; visible texts are W1 to W11 only;
the formats of existing files do not change.

## Phase 1: Setup

- [ ] T001 List the guarded files, their earlier-use records and their decisions in specs/4833-mg-4833-guard-files/data-model.md

## Phase 2: Foundational (blocks every story)

- [ ] T002 Write `core.guard_file` in tests/core_standalone/guard_file_check.cpp and register it in tests/fault_storage.cmake
- [ ] T003 Write the shared reader, the kept file and the decision line ("on the disk before anything else changes") in include/midigenesis/core/guard_file.h and src/core/guard_file.cpp

## Phase 3: User Story 1 - the spending limit survives (P1)

**Goal**: no send on a lost or damaged cost record. **Independent Test**: `core.api_verb_route`, `core.budget_journal_faults`

- [ ] T004 [P] [US1] Write `caseDamagedAmounts`, with a second program that asks for the room, in tests/ai/budget/budget_journal_check.cpp
- [ ] T005 [US1] Count damaged amounts once for each request, refuse with `journal.amount_unknown`, and add `lookAtJournal` in src/ai/budget_journal.cpp and include/midigenesis/ai/budget_journal.h
- [ ] T006 [P] [US1] Write `costRecordCase` (gone, damaged, one amount) in tests/ai/budget/api_verb_route_check.cpp
- [ ] T007 [US1] Refuse with `route.api.cost_record` before the reservation, and start a new record after the decision with the earlier calls, in src/ai/api_verb_route.cpp and include/midigenesis/ai/api_verb_route.h
- [ ] T008 [US1] Ask the person before the consent in src/gui/api_verb_transport.cpp and src/gui/api_verb_transport.h; test `costRecordGoneAsksThePerson` in tests/gui/test_send_rights.cpp

## Phase 4: User Story 2 - the call cap survives (P1)

**Goal**: Claude Code stays off without its settings. **Independent Test**: `test_claude_cli_settings_unreadable`

- [ ] T009 [US2] Write `goneWithEarlierRecords`, `goneBetweenSendAndStart`, `newSettingsOnlyByTheDecision` and `theDecisionReadsAgain` in tests/qt/test_claude_cli_settings_unreadable.cpp
- [ ] T010 [US2] Tell a first start from a file that is gone, and add `startNewSettings`, in src/qt/cli_studio_route.cpp and include/midigenesis/qt/cli_studio_route.h
- [ ] T011 [US2] Add the button with two presses in src/gui/cli_route_settings_panel.cpp and src/gui/cli_route_settings_panel.h; test `startWithNewSettings` in tests/gui/test_mg4793_unreadable_cli_route.cpp

## Phase 5: User Story 4 - a batch keeps its cap, records and release (P1)

**Goal**: no song is sent on a guess. **Independent Test**: `core.factory_drills`

- [ ] T012 [US4] Write the five rows (cap, records, reset time, safety stop, release) in tests/core_standalone/factory_drills_check.cpp
- [ ] T013 [US4] Write the checks in src/ai/factory/factory_guards.cpp and declare them in include/midigenesis/ai/factory.h
- [ ] T014 [US4] Refuse the start, record the decisions and count lost records at the worst case in src/ai/factory/factory_run.cpp and src/ai/factory/factory_cells.cpp
- [ ] T015 [US4] Name lost records and an unreadable release in src/ai/factory/factory_watch.cpp and src/cli/factory_batch_cli.cpp

## Phase 6: User Story 3 - never resent twice (P2)

**Goal**: no resend on a damaged list. **Independent Test**: `core.api_verb_route`

- [ ] T016 [US3] Write `damagedCallListCase` in tests/ai/budget/api_verb_route_check.cpp
- [ ] T017 [US3] Refuse with `route.api.calls_unreadable`, and never use a call number twice, in src/ai/api_verb_route.cpp

## Phase 7: Polish

- [ ] T018 Build and run the tests of specs/4833-mg-4833-guard-files/quickstart.md; keep the log
- [ ] T019 Run the plants F1 to F6 and G1 to G6 of specs/4833-mg-4833-guard-files/quickstart.md red, each one alone, and take them back; keep the logs
- [ ] T020 The owner says yes to W1 to W11 in specs/4833-mg-4833-guard-files/spec.md

## Dependencies

T002 and T003 come first. The four stories are independent of each other; US3 and US1 share src/ai/api_verb_route.cpp. T018 and T019
come last. T020 waits for the owner. US2 builds on MG-4793.

**Parallel**: T004 with T006; US2 with US4 (different files).

**Implementation strategy**: US1 and US4 guard money directly and can ship alone; US2 closes the gap that MG-4793 leaves; US3 last.
