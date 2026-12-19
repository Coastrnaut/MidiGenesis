# Tasks: A time stop keeps the finished work and lists the rest (MG-1631)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/time-stop.md, quickstart.md
**Tests**: requested by the ledger acceptance (`backlog.cap_0228.ac02_time_stop_keeps_last_section`).

## Phase 1: Setup

- [X] T001 Register the core check `time_stop_check` (tests/core_standalone/time_stop_check.cpp, mg_core_tests, links mg_core) as `backlog.cap_0228.ac02_time_stop_keeps_last_section` with PASS_REGULAR_EXPRESSION "time_stop_check: OK" in tests/workspace/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add `bool SharedBudget::timeUp() const` (true when maxWallMs > 0 and clock() - start >= maxWallMs) in include/midigenesis/orchestration/parallel_roles.h and src/orchestration/parallel_roles.cpp
- [X] T003 Add to include/midigenesis/orchestration/full_song_workflow.h: `FullSongOptions::clock` (std::function<std::int64_t()>, empty = steady clock; test seam), `struct RemainingWindow { section, track, fromBar, toBar, stage, key }`, `struct TimeStop { message; std::vector<int> completeSections; std::optional<int> lastCompleteSection; std::vector<RemainingWindow> remaining; }` and `std::optional<TimeStop> FullSongReport::timeStop`

## Phase 3: User Story 1 - the stop keeps the work (P1)

**Independent test**: planted stop in the orchestration stage with a counting clock and one worker.

- [X] T004 [US1] Write tests/core_standalone/time_stop_check.cpp: no-limit run has no time_stop and its report JSON equals a run with an unreached limit; planted stop: remaining = refused windows exactly (plan order), merged windows' notes all on the composed draft, complete sections = sections with no refused or failed window, last complete section, message has no part names or bar ranges, review stage skipped (`critique_stop` = `skipped_time_stop`), main unchanged, JSON `time_stop` fields; a stop before any section is complete reports none and keeps the foundation parts
- [X] T005 [US1] In src/orchestration/full_song_workflow.cpp create the SharedBudget (with options.clock) right after options validation; at the start of every window job (offline and provider) return Error{"orch.parallel.budget_time", ...} when `shared.timeUp()`; after the stages build TimeStop when budget.timeUp() and a window ended budget_exhausted; skip the review stage then (critiqueStop "skipped_time_stop", critiqueDetail says why); add `time_stop` to FullSongReport::toJson only when set

## Phase 4: User Story 2 - command line (P2)

- [X] T006 [US2] In src/cli_ws/ws_cli.cpp cmdCompose: `--time-limit SECONDS` (whole number 1..604800, else ws.cli.usage exit 2 before anything is opened) sets budget.maxWallMs; after a time stop print the message line, the complete sections line and the remaining parts list (contract), add `"time_stop": true` to the JSON answer and exit 9 (kBudget); add the option to the usage text
- [X] T007 [US2] Register `cli.ws_compose_time_limit_usage` (midigenesis_ws compose <scratch dir> --time-limit 0, PASS_REGULAR_EXPRESSION on the usage message) in tests/cli/CMakeLists.txt beside the other ws compose tests

## Phase 5: Polish

- [X] T008 Build mg_core_tests and midigenesis_ws (Release) through the build token
- [X] T009 Run the checks of quickstart.md

## Dependencies

T002, T003 before T005; T005 before T004 can pass; T006 after T003; T007 after T006.

## Parallel opportunities

T002 and T003 touch different files; T006 is independent of T005 apart from the record type.

## Implementation strategy

MVP = Phase 3 (the acceptance); Phase 4 makes it reachable from the command line.
