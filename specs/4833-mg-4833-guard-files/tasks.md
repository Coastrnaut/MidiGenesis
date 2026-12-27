# Tasks: Files that guard money or an approval are never guessed

**Input**: Design documents from `specs/4833-mg-4833-guard-files/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/guard-file.md

**Tests**: required. Each guarded rule has a plant (quickstart.md) that must turn the named test red.

**Rules for every task**: no provider is contacted; every file lies in the test's own temporary folder; visible texts are W1 to W6 and W8 to W16 only;
the formats of existing files do not change.

## Phase 1: Setup

- [ ] T001 List the guarded files, their earlier-use records and their decisions in specs/4833-mg-4833-guard-files/data-model.md

## Phase 2: Foundational (blocks every story)

- [x] T002 Write `core.guard_file` in tests/core_standalone/guard_file_check.cpp and register it in tests/fault_storage.cmake
- [x] T003 Write the shared reader, the kept file and the decision line ("on the disk before anything else changes") in include/midigenesis/core/guard_file.h and src/core/guard_file.cpp

## Phase 3: User Story 1 - the spending limit survives (P1)

**Goal**: no send on a lost or damaged cost record. **Independent Test**: `core.api_verb_route`, `core.budget_journal_faults`

- [x] T004 [P] [US1] Write `caseDamagedAmounts` (each line of a request, the opening, zero bytes in the middle, a cut-off last line), with a second program that asks for the room, in tests/ai/budget/budget_journal_check.cpp
- [x] T005 [US1] Count damaged amounts once for each request, settle only a booking that names the same request, refuse with `journal.amount_unknown`, and add `lookAtJournal` in src/ai/budget_journal.cpp and include/midigenesis/ai/budget_journal.h
- [x] T006 [P] [US1] Write `costRecordCase` (this song's, another song's, the shared record; each one gone, damaged, with one amount left, and a new song beside them) and `costRecordLostAmountsCase` (also a record that lost its last lines, an older copy, a decision that can't be recorded, and an unreadable list of a song with and without its own record) in tests/ai/budget/api_verb_route_check.cpp
- [x] T007 [US1] Look at every cost record under the limit lock, treat one without a recorded call as damaged (FR-009), refuse with `route.api.cost_record` or `route.api.limit_unreadable` before the reservation, and start only the named record anew after the decision ("missing or unreadable", `booked_micros`, `no_longer_counted`), in src/ai/api_verb_route.cpp and include/midigenesis/ai/api_verb_route.h
- [x] T008 [US1] Ask the person once for each record before the consent in src/gui/api_verb_transport.cpp and src/gui/api_verb_transport.h; test `costRecordGoneAsksThePerson` in tests/gui/test_send_rights.cpp

## Phase 4: User Story 2 - the call cap survives (P1)

**Goal**: Claude Code stays off without its settings. **Independent Test**: `test_claude_cli_settings_unreadable`

- [x] T009 [US2] Write `goneWithEarlierRecords`, `goneBetweenSendAndStart`, `newSettingsOnlyByTheDecision`, `newSettingsKeepTheProofLines` and `theDecisionReadsAgain` in tests/qt/test_claude_cli_settings_unreadable.cpp
- [x] T010 [US2] Tell a first start from a file that is gone, and add `startNewSettings` (under a lock; keeps the lines about a proof run), in src/qt/cli_studio_route.cpp and include/midigenesis/qt/cli_studio_route.h
- [x] T011 [US2] Add the button with two presses in src/gui/cli_route_settings_panel.cpp and src/gui/cli_route_settings_panel.h; test `startWithNewSettings` in tests/gui/test_mg4793_unreadable_cli_route.cpp

## Phase 5: User Story 4 - a batch keeps its cap, records and release (P1)

**Goal**: no song is sent on a guess. **Independent Test**: `core.factory_drills`

- [x] T012 [US4] Write the five rows (cap, records, reset time, safety stop, release; also what the list of things that need a person names) and the rows about `events.log` (every folder gone, one folder gone, one attempt gone, the log can't be read or is lost (FR-020), six damaged lines, a start beyond the known songs, a closed song folder, a missing and a changed request), and a runner at work, in tests/core_standalone/factory_drills_check.cpp
- [x] T013 [US4] Write the checks, and read the start lines of `events.log`, in src/ai/factory/factory_guards.cpp and declare them in include/midigenesis/ai/factory.h
- [x] T014 [US4] Look at the records before the request files, take a missing request from the song list, refuse every rerun while a start names no song, refuse the start, record the decisions and count lost records at the worst case, and refuse a start beside a live runner as one too many, in src/ai/factory/factory_run.cpp and src/ai/factory/factory_cells.cpp
- [x] T015 [US4] Name lost records and an unreadable release in src/ai/factory/factory_watch.cpp and src/cli/factory_batch_cli.cpp

## Phase 6: Polish

- [x] T016 Build and run the tests of specs/4833-mg-4833-guard-files/quickstart.md; keep the log
- [ ] T017 Run the plants F1 to F6 and G1 to G39 of specs/4833-mg-4833-guard-files/quickstart.md red, each one alone, and take them back; keep the logs
- [ ] T018 The owner says yes to W1 to W6 and W8 to W16 in specs/4833-mg-4833-guard-files/spec.md. If the owner changes a sentence, change it in the code and in spec.md, and change the tests that compare a part of it (tests/ai/budget/api_verb_route_check.cpp, tests/core_standalone/factory_drills_check.cpp, tests/core_standalone/guard_file_check.cpp, tests/gui/test_send_rights.cpp, tests/gui/test_mg4793_unreadable_cli_route.cpp, tests/qt/test_claude_cli_settings_unreadable.cpp), then run T016 again

## Dependencies

T002 and T003 come first. The three stories are independent of each other. User story 3 moved to MG-4776. US1 builds on MG-4716. T016 and T017
come last. T018 waits for the owner. US2 builds on MG-4793. FR-019 is recorded only together with MG-4916, which refuses a send whose start line can't be written.

**Parallel**: T004 with T006; US2 with US4 (different files).

**Implementation strategy**: US1 and US4 guard money directly and can ship alone; US2 closes the gap that MG-4793 leaves.
