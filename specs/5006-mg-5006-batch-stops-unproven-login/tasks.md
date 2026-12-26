# Tasks: A batch stops when a reply shows a wrong login or an unknown fault (MG-5006)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stop-messages.md, quickstart.md
**Tests**: required. Plants are patch files outside the repository, named in brackets; each puts one old fault back and must turn its test red.
A box is ticked from a build or test log only.

## Phase 1: Setup

- [ ] T001 The planted answers that used a made-up code to go on use a real one: tests/core_standalone/factory_drills_check.cpp, tests/core_standalone/factory_cells_check.cpp

## Phase 2: Foundational

- [ ] T002 `sessionFault`, `oneSongFailure`, `batchFaultAdvice` and the last lines of `classify()` in src/ai/factory/factory_run.cpp

## Phase 3: User Story 1 - A wrong login or an open session stops the batch (P1)

**Goal**: no further paid song. **Independent test**: a batch whose first reply shows the fault: one start.

- [ ] T003 [US1] Batch with the stand-in for Claude Code, figures that would allow the next song, first reply with an API key, a plugin, another model: no second start, then started again, in tests/cli/factory/test_factory_hold_before_start.cpp [session-fault-goes-on, other-model-goes-on, unknown-goes-on]
- [ ] T004 [US1] The run's stop with its code and message by contracts/stop-messages.md in src/ai/factory/factory_run.cpp; the words are checked in tests/core_standalone/factory_run_check.cpp [spend-text-for-all]
- [ ] T005 [US1] `stopped_text`: `{"files": ["reply-1.txt", ...]}`, no `reply_sha256`, in src/ai/factory/factory_run.cpp; checked in tests/core_standalone/factory_run_check.cpp [text-not-kept]
- [ ] T006 [US1] A call that ended with another code, and a safety stop, still show the login: src/ai/factory/factory_run.cpp, tests/core_standalone/factory_run_check.cpp [end-code-hides-login, safety-stop-hides-login]
- [ ] T007 [US1] Two songs at a time: the one that runs is recorded, in tests/core_standalone/factory_run_check.cpp

## Phase 4: User Story 2 - An unknown failure stops the batch (P1)

**Goal**: no guess. **Independent test**: a code that no rule names: one send.

- [ ] T008 [US2] A code that no rule names, a server error of another route and a program that can't be started stop the batch, in tests/core_standalone/factory_run_check.cpp [unknown-goes-on]
- [ ] T009 [US2] Each failure of one song (refusal, malformed, timeout and the rest of FR-004, one case per code): the next song is sent, in tests/core_standalone/factory_run_check.cpp [every-failure-stops]

## Phase 5: What is not another model (FR-009)

- [ ] T012 [US1] Claude Code's own error text, the same text with a usage limit, a helper model in the result's usage summary, and a mixed batch, in tests/cli/factory/test_factory_hold_before_start.cpp (the reader in src/ai/provider/claude_cli_stream.cpp already does this) [own-text-is-a-model, helper-is-a-model]
- [ ] T013 [US1] A record of an earlier version with the label, in tests/core_standalone/factory_run_check.cpp [old-label-stops]

## Phase 6: Polish

- [ ] T010 docs/cli/README.md: the table of these stops
- [ ] T011 Run quickstart.md and every plant; keep the logs outside the repository

## Dependencies

T002 before the rest. US1 and US2 share T002 and T004.

## Parallel work

T003 is in a file of its own and can be written beside T004 to T009. T010 can be written at any time.

## Implementation strategy

T002 with T003 and T004 is the smallest step that saves money; T005 and T006 complete it.
