# Tasks: A send without any output is named (MG-4200)

**Input**: Design documents from `specs/4200-mg-4200-send-without-output-is-named/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/messages.md

**Tests**: the ledger row asks for a planted fault, so tests are part of the work.

**The code is written; a box is ticked only when a test result shows the task.**

## Phase 1: Setup

- [X] T001 Cut the branch from `feat/mg-4182-one-reading` after its publication and bind MG-4200 to this folder (lead), .autonomy/ledger.json

## Phase 2: Foundational

- [ ] T002 A mode of the stand-in for Claude Code that starts, reads the request, writes nothing for a set time and then writes a given stream or ends, tests/tools/fake_claude_cli.cpp
- [ ] T003 A value in the route's settings for the limit in milliseconds, 5 minutes unless a test sets it, and the callback with the seconds since the start, include/midigenesis/qt/claude_cli.h and include/midigenesis/ai/factory.h

## Phase 3: User Story 1 - A silent send is seen after five minutes (P1)

**Goal**: status, run output and `events.log` name the silent send.

**Independent Test**: the stand-in of T002 with a limit of one second.

- [ ] T004 [US1] Test: the run prints the line of contracts/messages.md once and `events.log` holds one `no_output` entry; the planted fault is the stand-in that writes nothing, tests/cli/factory/test_factory_cli_route.cpp
- [ ] T005 [US1] Test: `factory status` shows the message and `no_output_seconds` for a cell that is `sending` with a live runner, "300 or more"; nothing at 299 s, without a live runner, for an ended send, for a clock set back, or when `events.log` cannot be read; `factory watch` prints the entry; a silent send over a planted route without the callback gives no message (FR-008), tests/core_standalone/factory_run_check.cpp
- [ ] T006 [US1] Call the callback once when nothing has come in the answer stream for the limit, src/qt/claude_cli.cpp
- [ ] T007 [US1] Pass the callback through the route, src/qt/factory_cli_route.cpp
- [ ] T008 [US1] Print the line and write the entry, src/ai/factory/factory_run.cpp
- [ ] T009 [US1] Show the message in `factory status` and its JSON answer, src/ai/factory/factory_run.cpp

## Phase 4: User Story 2 - A slow start gives no false alarm (P1)

**Goal**: any output before the limit prevents the message for good.

**Independent Test**: the stand-in writes one line before the limit and is then silent for longer than the limit.

- [ ] T010 [US2] Test: first line before the limit, then silence: no line and no entry; text on the error channel alone does not prevent the message, tests/cli/factory/test_factory_cli_route.cpp
- [ ] T011 [US2] Count only the answer stream, and only until its first byte, src/qt/claude_cli.cpp

## Phase 5: User Story 3 - The person decides, the program only tells (P1)

**Goal**: nothing acts on the message, and it goes away.

**Independent Test**: count the starts of the stand-in and compare the attempt's record before and after.

- [ ] T012 [US3] Test: after the message the state stays `sending`, one start is counted, the record is unchanged, the exit codes of `factory status` and `factory watch` are as before, and the time limit still ends the send as today, tests/cli/factory/test_factory_cli_route.cpp
- [ ] T013 [US3] Test: output after the message gives one `first_output` entry and one printed line, and the status no longer shows the message, tests/cli/factory/test_factory_cli_route.cpp
- [ ] T014 [US3] Call the callback once more at the first output after the message; write entry and line, src/qt/claude_cli.cpp and src/ai/factory/factory_run.cpp
- [ ] T020 [US3] The status needs both facts, the entry and a stored answer without a byte, and a `first_output` entry that cannot be written is tried again at the heartbeat, src/ai/factory/factory_run.cpp and factory_watch.cpp; test with a planted refusal of the entry, tests/core_standalone/factory_run_check.cpp (FR-013, SC-004)
- [ ] T015 [US3] Test: the new entries do not count as progress for the stall alarm, tests/core_standalone/factory_run_check.cpp

## Phase 6: Polish

- [ ] T016 [P] Describe the message, what a person can do and that `STOP` does not end a running send, docs/cli/README.md
- [ ] T017 Test: request bytes and arguments are the same as before, and the message holds no prompt text, song text or login folder, tests/cli/factory/test_factory_cli_route.cpp
- [ ] T018 Planted fault: without the call in the reading loop T004 fails; then put it back, src/qt/claude_cli.cpp
- [ ] T019 Run the product guards with `ctest --preset agent-ninja-product`, tests/gate_scope.cmake

## Dependencies & Execution Order

- T002 and T003 before everything else. T004 and T005 before T006 to T009.
- User Stories 2 and 3 need the callback of T006.
- T018 and T019 come last.

## Parallel Example

T002 and T003 touch different files. T016 can be written at any time.

## Implementation Strategy

User Story 1 alone already shows the silent send. User Story 2 must come in the same build, because without it the message could be a false alarm.
