# Tasks: A factory run stops at every usage limit that Claude Code names today (MG-4047)

**Input**: Design documents from `specs/4047-mg-4047-cli-limit-wordings/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/limits.md

**Tests**: asked for by the lead: a fixture for each wording, and the old rule as planted fault.

A task is ticked only after its tests have run.

## Phase 1: Setup

- [x] T001 The wordings of the page as fixtures, one line each with its kind, in tests/fixtures/claude_cli/limit_wordings.jsonl; streams for the fake program and tests/fixtures/claude_cli/README.md (FR-002)

## Phase 2: Foundation

- [x] T002 `CliLimit`, `cliLimitFromText` and `cliLimitJson` (kind, source, words, model, reset_text, resets_at null when unknown) in include/midigenesis/ai/claude_cli.h and src/ai/provider/claude_cli_stream.cpp (FR-004, FR-006, FR-013)

## Phase 3: User Story 1 - the run ends at the first limit (P1)

**Independent test**: a planted run of four cells whose second reply is a limit makes two sends.

- [x] T003 [US1] The parser reads the words of the error result and gives a code for each kind and for a throttle in src/ai/provider/claude_cli_stream.cpp (FR-001, FR-002, FR-011, FR-012)
- [x] T004 [US1] The rejected rate-limit event first, through `readingFromStream` of MG-3929, in src/ai/provider/claude_cli_stream.cpp (FR-001)
- [x] T005 [US1] The class of each code and the run's end in src/ai/factory/factory_run.cpp; the route hands the limit over in src/qt/factory_cli_route.cpp (FR-005)
- [x] T006 [US1] Tests of every wording and event type in tests/qt/test_claude_cli_stream.cpp, of the run in tests/core_standalone/factory_run_check.cpp, and through the fake program in tests/cli/factory/test_factory_cli_route.cpp (SC-001, SC-002)
- [x] T007 [US1] Planted fault: one build whose `cliLimitFromText` knows only the three old wordings; the wordings test and the route test must fail (Story 1 scenario 3)

## Phase 4: User Story 2 - what fits the limit, and its name (P1)

**Independent test**: one planted run per kind; an interleave of two models.

- [x] T008 [US2] Run codes, messages and the record's `limit` in src/ai/factory/factory_run.cpp (FR-006)
- [x] T009 [US2] `sessionLimitUntil` and the hold before a known reset time, at most six hours after the attempt, in src/ai/factory/factory_run.cpp and include/midigenesis/ai/factory.h (FR-007)
- [x] T010 [US2] Arms of a limited model stop, the others go on; the hold for all runs of the plan, in src/ai/factory/factory_interleave.cpp (FR-007, FR-008)
- [x] T011 [US2] Tests in tests/core_standalone/factory_run_check.cpp and tests/core_standalone/factory_interleave_check.cpp (SC-004, SC-005, SC-006)

## Phase 5: User Story 3 - words in a song (P1)

**Independent test**: each wording inside a model text, with a good end and with another error.

- [x] T012 [US3] Only Claude Code's own words are read, never the model's last text, in src/ai/provider/claude_cli_stream.cpp; tests in tests/qt/test_claude_cli_stream.cpp (FR-003, SC-003)

## Phase 6: User Story 5 - a new error never fails a whole plan (P1)

**Independent test**: planted runs with an ended login, an overload, and an unknown error once and twice in a row.

- [x] T013 [US5] `cliLoginEnded`, `cliOverloaded`, `cliErrorKey` in src/ai/provider/claude_cli_stream.cpp; their ends and the repeated error in src/ai/factory/factory_run.cpp and factory_interleave.cpp (FR-015, FR-016)
- [x] T014 [US5] Tests in the four test files of T006 and T011 (SC-007)

## Phase 7: User Story 4 - the refused cell stays open (P2)

**Independent test**: start the planted run again, then rerun the refused cell.

- [x] T015 [US4] A refused cell counts as open in src/ai/factory/factory_run.cpp and factory_interleave.cpp; the next action names the rerun; tests in tests/core_standalone/factory_run_check.cpp (FR-009, FR-010)

## Phase 8: Polish

- [x] T016 The section in docs/cli/README.md (FR-014)
- [x] T017 The targeted tests of the changed areas, the interface index and the product guards on the combined commit (gate 4c review 2026-12-25: gate 4c build-release and product run passed, including core.factory_run, core.factory_interleave, test_claude_cli_stream, cli.factory_cli_route and governance.interface_index)

## Dependencies

T001 and T002 come first. T003 before T004 to T006. Story 2 needs T005. Story 3 needs T003. Story 5 needs T003 and T005. Story 4 needs T005. T004 needs the reader of MG-3929 in the tree. T007 and T017 come last.

## Parallel work

T016 can be written beside any story. The stories share source files, so their code is written one after the other.

## Implementation strategy

Story 1 alone already ends the damage. It goes into a drop first when time is short; the event (T004) follows with MG-3929.

## Phase 9: Convergence

- [x] T018 Stop the refused arm's own model too when a model limit names another family, in src/ai/factory/factory_interleave.cpp, with a test in tests/core_standalone/factory_interleave_check.cpp per FR-008 (partial)
- [x] T019 Say in the run's message for a throttle that the login's own limit was not reached, in src/ai/factory/factory_run.cpp, with a test in tests/core_standalone/factory_run_check.cpp per US1/AC4 (partial)
- [x] T020 Correct the older sentence in docs/cli/README.md that every usage-limit refusal stops the run per FR-014 (contradicts)

## Phase 10: Correction (lead 2026-12-22, FR-017)

- [x] T021 Test first: the throttle line of tests/fixtures/claude_cli/limit_wordings.jsonl through `factory run` gives exit 4, factory.rate_limited and a next step beginning "wait a while", and the same through `factory interleave`, in tests/cli/factory/test_factory_cli_route.cpp per FR-017 (contradicts) (gate 4c review 2026-12-25: cli.factory_cli_route passed in gate 4c (test_factory_cli_route.cpp:461-479: throttle line of limit_wordings.jsonl gives exit 4, factory.rate_limited, 'wait a while'); the interleave half is checked in core.factory_interleave (factory_interleave_check.cpp:342-347), passed)
- [x] T022 Decide spendLike by kind and code in src/ai/factory/factory_run.cpp: RateLimited and Overloaded before spendLike in classify; the word search only for InvalidRequest and ServerError failures whose code is not one of ours (cli.*, factory.*), without "login" per FR-017 (contradicts) (gate 4c review 2026-12-25: spendLike in src/ai/factory/factory_run.cpp:79-90 decides by kind and code, words only for InvalidRequest/ServerError outside cli.*/factory.*, no 'login'; cli.factory_cli_route passed in gate 4c)
- [ ] T023 Planted: today's order (spendLike before the rate-limit rule) makes T021 fail; revert per FR-017

- [x] T024 Test first: an invented stream of the weekly-limit shape (text, continuation, rejected seven_day event, `<synthetic>` 429 message, error result) gives cli.weekly_limit with resets_at from the event, never cli.model_swap; a 429 without a rejected window and with the throttle words gives cli.rate_limited, in tests/qt/test_claude_cli_stream.cpp per FR-018 (gate 4c review 2026-12-25: weeklyLimitShape in tests/qt/test_claude_cli_stream.cpp:368 (weekly_limit_shape.jsonl), test_claude_cli_stream passed in gate 4c)
- [x] T025 Keep the text before a usage limit as reply-N.txt, name it incomplete in the record and the next step, and name the reset time from resets_at in the halt message, in src/ai/factory/factory_run.cpp, with a check in tests/core_standalone/factory_run_check.cpp per FR-018 (gate 4c review 2026-12-25: factory_run_check.cpp:1541-1542 checks reply-1.txt kept, incomplete and 'an incomplete song'; core.factory_run passed in gate 4c)

## Phase 11: Convergence

- [x] T026 Name the exception of MG-3911 in spec.md: a session limit does not hold a run that was approved again for another login per FR-007 (partial)

## Gate 4c review (2026-12-25)

- T023 stays open: the planted run (today's order makes T021 fail) has no log in group-logs/g1 (converge.md).
