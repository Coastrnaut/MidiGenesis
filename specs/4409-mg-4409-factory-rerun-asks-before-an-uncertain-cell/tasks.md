# Tasks: factory rerun asks before it sends an uncertain song again (MG-4409)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/rerun-refusal.md, quickstart.md in this folder

**Prerequisites**: plan.md, spec.md

**Tests**: requested; written first and red for the right reason on today's code.

**Organization**: by user story. A box is ticked only from a build and a log.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Read every rerun in tests/core_standalone/factory_run_check.cpp (the lines in research.md R5) and note in the commit message which of them rerun an uncertain song
- [ ] T002 Tell the lead before the merge that `factory rerun` needs `--accept-uncertain` for uncertain songs from this version on (docs/cli/README.md names it), so that Music hears it before a new program is used

## Phase 2: Foundational

- [ ] T003 Add `acceptUncertain` (default false) to `RunOptions` and declare the function that says whether a rerun of a cell needs the acceptance in include/midigenesis/ai/factory.h

## Phase 3: User Story 1 - A song that may have been paid is not sent again unasked (P1)

**Goal**: the refusal, the option, exactly one send.

**Independent Test**: cli.factory_rerun_uncertain and the new cases of core.factory_run.

- [ ] T004 [US1] tests/cli/factory/test_factory_rerun_uncertain.cpp (new) and its CTest cli.factory_rerun_uncertain in tests/cli/CMakeLists.txt: a planted uncertain song; the command typed in `midigenesis` (mock route) and in `midigenesis_ws` (stand-in for Claude Code that counts all starts, version and help questions too): exit 2, `factory.rerun_uncertain`, the words "may already have been paid for" and `--accept-uncertain`, count 0, no attempt-2; with `--detach` the same and no runner.log; with `--accept-uncertain` one send, attempt-2 with the planned text, attempt-1 byte for byte as before (FR-001 to FR-004)
- [ ] T005 [US1] tests/core_standalone/factory_run_check.cpp: the same on `runFactory` with a counting route and a resolver that notes every call (0 calls on refusal); a send of another runner that dies between the two looks (its lock is removed inside the resolver) is refused after the lock with 0 sends (FR-004); one `uncertain_accepted` line with cell, try and new try after an accepted send, none after a start that fails before the send (FR-008)
- [ ] T006 [US1] src/ai/factory/factory_run.cpp: the function over `cellStates(run, runnerAlive(...))`, the first check beside `safetyStopOf` and the second after `recoverSending`, code and message of contracts/rerun-refusal.md
- [ ] T007 [US1] src/ai/factory/factory_run.cpp: the event line `uncertain_accepted` beside the `start` line of the new try
- [ ] T008 [US1] src/cli/factory_batch_cli.cpp: the flag `--accept-uncertain`; the sentence that names it added to the refusal; `--detach` asks the function before it starts the runner and hands the option on
- [ ] T009 [US1] src/cli/factory_batch_cli.cpp: the line of the dry run (FR-010) and the help text of `rerun`; the dry-run case in tests/cli/factory/test_factory_rerun_uncertain.cpp

## Phase 4: User Story 2 - Everything else starts as before (P1)

**Goal**: no new refusal for songs with a known end, none in batches.

**Independent Test**: the cases below in the two test files.

- [ ] T010 [US2] tests/cli/factory/test_factory_rerun_uncertain.cpp: a held, a failed and a refused song each rerun without the option with one send (FR-005); `factory run --accept-uncertain`, and the same with plan, interleave and status: exit 2, `cli.usage`, 0 sends (FR-006)
- [ ] T011 [US2] tests/core_standalone/factory_run_check.cpp: a batch of three songs with one uncertain, attended and unattended: two sends, exit code 3, the uncertain song's files unchanged (FR-007); safety stop and live runner answer as before with the option set
- [ ] T012 [US2] src/cli/factory_batch_cli.cpp: refuse the option for every command except `rerun`, before anything is read
- [ ] T013 [US2] tests/core_standalone/factory_run_check.cpp: give the acceptance to the existing reruns of uncertain songs found in T001; no other claim of these tests changes

## Phase 5: User Story 3 - The studio asks once, and its yes counts (P2)

**Goal**: one question, one send.

**Independent Test**: test_factory_panel.

- [ ] T014 [US3] tests/gui/test_factory_panel.cpp: after the yes exactly one new try and no refusal (the existing case stays green); a table that says "failed" while the folder says uncertain: 0 sends, the page shows the message, reads the folder again, and the next press asks (FR-009)
- [ ] T015 [US3] src/gui/factory_run_page.cpp and src/gui/factory_run_page.h: `rerunSelected` hands the yes to `launch`; `done` refreshes the table on `factory.rerun_uncertain`

## Phase 6: Polish

- [ ] T016 [P] docs/cli/README.md: the usage block of `rerun`, the paragraphs on uncertain songs, on `cli.network`, on `--detach` and on a silent send name the refusal and the option (FR-011)
- [ ] T017 [P] docs/guides/troubleshooting.md, "After a crash": one sentence for the song factory's command line (FR-011)
- [ ] T018 Planted faults of the table in spec.md, one build each, each turns exactly its test red; written down in the commit message of the tests
- [ ] T019 Run quickstart.md, steps 1 to 3

## Dependencies

T003 before all code. T004 and T005 before T006 to T009. T006 before T008, T013 and T015. T010 to T013 after T008. T016 and T017 any time after T008. T018 and T019 last.

## Parallel Example

T004 and T005 (two files) together; T016 and T017 together.

## Implementation Strategy

User story 1 alone closes the fault. Stories 2 and 3 have to be in the same merge: without them the studio's yes would be refused.
