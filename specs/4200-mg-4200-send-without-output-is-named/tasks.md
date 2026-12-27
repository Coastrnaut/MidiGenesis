# Tasks: A send without any output is named (MG-4200)

**Input**: Design documents from `specs/4200-mg-4200-send-without-output-is-named/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/messages.md

**Tests**: the ledger row asks for a planted fault, so tests are part of the work.

**The code is written; a box is ticked only when a test result shows the task.**

## Phase 1: Setup

- [X] T001 Cut the branch from `feat/mg-4182-one-reading` after its publication and bind MG-4200 to this folder (lead), .autonomy/ledger.json

## Phase 2: Foundational

- [X] T002 A mode of the stand-in for Claude Code that starts, reads the request, writes nothing for a set time and then writes a given stream or ends, tests/tools/fake_claude_cli.cpp
- [X] T003 A value in the route's settings for the limit in milliseconds, 5 minutes unless a test sets it, and the callback with the seconds since the start, include/midigenesis/qt/claude_cli.h and include/midigenesis/ai/factory.h

## Phase 3: User Story 1 - A silent send is seen after five minutes (P1)

**Goal**: status, run output and `events.log` name the silent send.

**Independent Test**: the stand-in of T002 with a limit of one second.

- [X] T004 [US1] Test: the run prints the line of contracts/messages.md once and `events.log` holds one `no_output` entry; the planted fault is the stand-in that writes nothing, tests/cli/factory/test_factory_cli_route.cpp
- [X] T005 [US1] Test: `factory status` shows the message and `no_output_seconds` for a cell that is `sending` with a live runner, "300 or more"; nothing at 299 s, without a live runner, for an ended send, for a clock set back, or when `events.log` cannot be read; `factory watch` prints the entry; a silent send over a planted route without the callback gives no message (FR-008), tests/core_standalone/factory_run_check.cpp
- [X] T006 [US1] Call the callback once when nothing has come in the answer stream for the limit, src/qt/claude_cli.cpp
- [X] T007 [US1] Pass the callback through the route, src/qt/factory_cli_route.cpp
- [X] T008 [US1] Print the line and write the entry, src/ai/factory/factory_run.cpp
- [X] T009 [US1] Show the message in `factory status` and its JSON answer, src/ai/factory/factory_run.cpp

## Phase 4: User Story 2 - A slow start gives no false alarm (P1)

**Goal**: any output before the limit prevents the message for good.

**Independent Test**: the stand-in writes one line before the limit and is then silent for longer than the limit.

- [X] T010 [US2] Test: first line before the limit, then silence: no line and no entry; text on the error channel alone does not prevent the message, tests/cli/factory/test_factory_cli_route.cpp
- [X] T011 [US2] Count only the answer stream, and only until its first byte, src/qt/claude_cli.cpp

## Phase 5: User Story 3 - The person decides, the program only tells (P1)

**Goal**: nothing acts on the message, and it goes away.

**Independent Test**: count the starts of the stand-in and compare the attempt's record before and after.

- [X] T012 [US3] Test: after the message the state stays `sending`, one start is counted, the record is unchanged, the exit codes of `factory status` and `factory watch` are as before, and the time limit still ends the send as today, tests/cli/factory/test_factory_cli_route.cpp
- [X] T013 [US3] Test: output after the message gives one `first_output` entry and one printed line, and the status no longer shows the message, tests/cli/factory/test_factory_cli_route.cpp
- [X] T014 [US3] Call the callback once more at the first output after the message; write entry and line, src/qt/claude_cli.cpp and src/ai/factory/factory_run.cpp
- [X] T020 [US3] The status needs both facts, the entry and a stored answer without a byte, and a `first_output` entry that cannot be written is tried again at the heartbeat, src/ai/factory/factory_run.cpp and factory_watch.cpp; test with a planted refusal of the entry, tests/core_standalone/factory_run_check.cpp (FR-013, SC-004)
- [X] T015 [US3] Test: the new entries do not count as progress for the stall alarm, tests/core_standalone/factory_run_check.cpp

## Phase 6: Polish

- [X] T016 [P] Describe the message, what a person can do and that `STOP` does not end a running send, docs/cli/README.md
- [X] T017 Test: request bytes and arguments are the same as before, and the message holds no prompt text, song text or login folder, tests/cli/factory/test_factory_cli_route.cpp
- [X] T018 Planted fault: without the call in the reading loop T004 fails; then put it back, src/qt/claude_cli.cpp
- [X] T019 Run the product guards with `ctest --preset agent-ninja-product`, tests/gate_scope.cmake **Result**: product guards: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: 4,764 tests, 0 failed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Dependencies & Execution Order

- T002 and T003 before everything else. T004 and T005 before T006 to T009.
- User Stories 2 and 3 need the callback of T006.
- T018 and T019 come last.

## Parallel Example

T002 and T003 touch different files. T016 can be written at any time.

## Implementation Strategy

User Story 1 alone already shows the silent send. User Story 2 must come in the same build, because without it the message could be a false alarm.

## Converge

Read against commit ca46a299a6, built and run (see the results). File names: run = tests/core_standalone/factory_run_check.cpp, route = tests/cli/factory/test_factory_cli_route.cpp, fake = tests/tools/fake_claude_cli.cpp, factory_run.cpp = src/ai/factory/factory_run.cpp, factory_watch.cpp = src/ai/factory/factory_watch.cpp, claude_cli.cpp = src/qt/claude_cli.cpp, factory_cli_route.cpp = src/qt/factory_cli_route.cpp, guide = docs/cli/README.md.

| Item | Met by | Gap |
|---|---|---|
| FR-001 | factory_run.cpp:671; test run:448, route:988 | none |
| FR-002 | factory_run.cpp:679; test run:450, route:987 | none |
| FR-003 | claude_cli.cpp:310, factory_run.cpp:1040; test route:570, run:462 | none |
| FR-004 | claude_cli.cpp:330 (standard output only); test route:564, route:587 | none |
| FR-005 | test run:458, run:483, route:574, route:988, route:973 | none |
| FR-006 | test run:470, route:582 | none |
| FR-007 | factory_run.cpp:681; test run:483; guide:1030 | none |
| FR-008 | factory_cli_route.cpp:38: only this route passes the limit; test run:442 | none |
| FR-009 | the texts are compared word for word, so nothing else can stand in them: note run:447, log entry run:460, printed lines run:481; the whole output without the prompt route:575 | none |
| FR-010 | test route:594 | none |
| FR-011 | guide:1030 | none |
| FR-012 | test route:553 (the stand-in, limits of a test) and run:423 | none |
| FR-013 | factory_run.cpp:675, factory_run.cpp:794, factory_watch.cpp:222; test run:465, run:454, run:456, run:500 | none |
| SC-001 | as FR-001: the message at 300 s | none |
| SC-002 | as FR-004 | none |
| SC-003 | as FR-005 | none |
| SC-004 | as FR-006 and FR-013 | none |
| SC-005 | as FR-011; an independent reader read the page on 2026-12-23: it says what the message means and what one can do | none |
| US1 scenarios 1 to 4 | as FR-001 to FR-003; run:445 and run:451 (299 s) | none |
| US2 scenario 1 | as FR-004 | none |
| US3 scenarios 1 to 4 | as FR-005, FR-006, FR-013 and FR-010 | none |

Results (logs and patches are kept outside the repository, in MidiGenesis-tmp/mg4119-logs and MidiGenesis-tmp/spec-handover):

- 2026-12-23, commit 751711186f: 160 of 163 tests passed in the first run, among them all that this feature names
  (joint-tip-751711186f-ctest.log). The three others were not about this feature: two needed a helper program that was not built and passed
  after it was (joint-tip-751711186f-ledger-rerun.log); docs.jargon_check was corrected in e8b0e48820.
- 2026-12-23, commit cb73a28c24 (adds two test cases of MG-4210 and MG-4250): all 49 factory and docs.jargon tests pass (try-cb73a28c24-ctest.log).
- Planted fault of T018, no call for a silent send: cli.factory_cli_route fails in four checks (planted-five-together.log, lines 267-279).
- In the same build a second change, the status naming a silent send without the entry in the run's notes: core.factory_run fails (line 61).
- Different from the words of T003: the callback says only whether output came; `factory status` works out the seconds since the start itself.
- 2026-12-23, commit 699e55b8f9, with the longer text of the guide: all 62 factory and docs.jargon tests pass (tip-699e55b8f9-ctest.log). The lines of test_factory_ask and test_factory_panel in this log don't count: their program was older than the code.
- Open: the product guards.
