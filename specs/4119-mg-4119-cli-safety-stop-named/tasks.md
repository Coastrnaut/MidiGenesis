# Tasks: A safety stop by Claude is named and never sent again unchanged (MG-4119)

**Input**: Design documents from `specs/4119-mg-4119-cli-safety-stop-named/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/safety-stop.md, quickstart.md

**Tests**: requested (tests first, made-up fixtures only, fakes only).

## Phase 1: Setup

- [x] T001 Write made-up fixtures in tests/fixtures/claude_cli/: safety_stop.jsonl (init, thinking-only assistant, notice, retry user line with "isSynthetic": true and "refusal_retry": true, system "model_refusal_no_fallback" with "api_refusal_category": "fake_category", a "<synthetic>" assistant with stop_reason "refusal", a result with is_error true, subtype success, stop_reason "refusal", terminal_reason "api_error", safety_stops 2), safety_stop_text.jsonl (the same with model text in the first assistant message), safety_stop_bare.jsonl (only the result, no system event and no retry line), safety_stop_retry_ok.jsonl (retry line then a good final answer, is_error false); name them in tests/fixtures/claude_cli/README.md

## Phase 2: Foundational (tests first)

- [x] T002 [P] Reader cases in tests/qt/test_claude_cli_stream.cpp: each safety fixture gives cli.safety_stop (not ok, not retryable) with the block of data-model.md ("category" fake_category, else "unknown"; "terminal_reason" or empty; "safety_stops" 2 or null; "retries"), safety_stop_retry_ok gives ok with refusal_retries 1, model_swap.jsonl still gives cli.model_swap, cliSyntheticUserLine is false for the retry line and true for an ordinary synthetic line
- [x] T003 [P] Factory cases in tests/core_standalone/factory_run_check.cpp: three cells with the middle one stopped (cells 1 and 3 sent, no halt, cell 2 held, class safety_stop, code cli.safety_stop, the contract's next step); two stopped cells in a row then a good one (no factory.repeated_error); safety_stop_text keeps reply.txt with text_kept and incomplete true and no joined.txt; with and without allow_continuation the class is safety_stop, not continued; the same in an interleave of two runs

## Phase 3: User Story 1 - A safety stop is named (P1)

**Independent test**: T002 passes.

- [x] T004 [US1] Add the safety fields to CliStreamRecord in include/midigenesis/ai/claude_cli.h (category, stop_reason, terminal_reason, safety_stops optional, retries, refusalRetries)
- [x] T005 [US1] In src/ai/provider/claude_cli_stream.cpp: cliSyntheticUserLine returns false when "refusal_retry" is true; parseCliStream counts retry lines, reads the system event's api_refusal_category, and after the usage-limit rule returns cli.safety_stop (FailureKind::Refusal, retryable false) with the contract's message when the result has is_error true and stop_reason "refusal"; streamRecordJson writes "safety_stop" and "refusal_retries"

## Phase 4: User Story 2 and 3 - Never sent again, not an unknown error, not a continuation (P1)

**Independent test**: T003 and T007 pass.

- [x] T006 [US2] In src/ai/factory/factory_run.cpp: classify returns {"safety_stop","held","",<next step>} for code cli.safety_stop before the continuation and output-limit branches; the record gets the safety_stop block (from the stream record) with text_kept and incomplete; text that came is kept by keepReply; no join; no halt; errorKey stays empty
- [x] T007 [P] [US2] CLI cases in tests/cli/factory/test_factory_cli_route.cpp: factory run with the fake on safety_stop.jsonl holds the cell; a second factory run sends nothing; factory rerun --cell N is refused with factory.safety_stop_unchanged and zero sends, before consent; an old record written by hand with code cli.model_swap beside a copy of the made-up stream is refused too, and its record bytes are unchanged; factory status names it "a safety stop recorded under an older name"; a model_swap record with a really other model is not named; factory post on the kept reply is refused with factory.reply_incomplete
- [x] T008 [US2] In src/ai/factory/factory_run.cpp: a function that decides "last attempt is a safety stop" by record code and by the stream (contract rule 4), used by rerun before consent to refuse with factory.safety_stop_unchanged and the contract's words
- [x] T009 [US3] In src/ai/factory/factory_join.cpp: streamFacts uses cliSyntheticUserLine, so the retry line marks no cut and gives no synthetic_message sign; src/qt/claude_cli.cpp needs no change (it calls the same function), checked by reading

## Phase 5: User Story 4 and 5 - Text kept, status, studio (P2, P3)

- [x] T010 [US4] In src/orchestration/factory_post.cpp: class safety_stop is refused with factory.reply_incomplete
- [x] T011 [US5] In src/ai/factory/factory_cells.cpp (status): a held cell of class safety_stop counts as refused and is named "stopped by Claude's safety check" with its next step; old records of contract rule 4 are named "a safety stop recorded under an older name (CODE)"; no file is written
- [x] T012 [P] [US5] Studio case in tests/gui/test_ai_verbs_gui.cpp: a transport answering failureCode cli.safety_stop leaves the send control disabled and the status names the code and the words; nothing is written

## Phase 5b: User Story 6 - Claude Code's own second try (P2)

- [x] T016 [P] [US6] Tests: safety_stop_retry_ok through factory run (held, class safety_retried, reply.txt kept, retries 1) in tests/core_standalone/factory_run_check.cpp; post refused before acceptance, accept-retry with a wrong sha256 refused, with the right one acceptance.json written and post accepted, in tests/cli/factory/test_factory_cli_route.cpp
- [x] T017 [US6] In src/ai/factory/factory_run.cpp: classify an ok answer with refusalRetries > 0 as {"safety_retried","held"} before the continuation rules, keep reply.txt, write the safety_stop block; in src/ai/factory/factory_cells.cpp: acceptRetry (FR-015) and the accepted state in withAcceptedJoin and status; include/midigenesis/ai/factory.h declares acceptRetry
- [x] T018 [US6] The CLI verb `factory accept-retry` in src/cli/factory_cli.cpp (and its help), and in src/orchestration/factory_post.cpp refuse class safety_retried without acceptance with factory.safety_retry_unaccepted

## Phase 6: Polish

- [x] T013 docs/cli/README.md: the code cli.safety_stop, class safety_stop, factory.safety_stop_unchanged, the old-name note and that the retry line is no continuation
- [x] T014 Planted faults (one rebuild): the safety rule moved after the unknown-error rule (T002 and T003 fail), the retry line counted as a continuation (T003 fails without allow_continuation); revert after
- [ ] T015 Targeted tests of cycle-time rule 2 with logs: the feature's tests, the factory, claude_cli and studio suites, governance.interface_index and governance.r6_test_honesty

## Dependencies

T001 before T002/T003/T007/T012; T004 before T005; T005 before T006, T008, T009; T006 before T010, T011; T014 and T015 last.

## Parallel examples

T002, T003, T007 and T012 touch different test files and can be written together after T001.

## Implementation strategy

MVP is US1 plus US2 (named and never sent again); US3 to US5 follow in the same build. The MG-4047 correction on this
branch has its own tasks in specs/4047-mg-4047-cli-limit-wordings/tasks.md, Phase 10 (FR-017).

## Phase 7: Research's ruling and the real cases (lead 2026-12-22)

- [x] T019 [US6] Case fixtures and checks per FR-017: no continuation allowed held, allowed without text an answer with a mark, text before the stop held; safety_stopped count and bench mark, in tests/core_standalone/factory_run_check.cpp and tests/cli/factory/test_factory_cli_route.cpp
- [x] T020 [US6] A second try that reaches the output maximum is held with both reasons per FR-018, in src/ai/factory/factory_run.cpp, src/orchestration/factory_post.cpp, with an invented stream of the shape of w471 in tests/core_standalone/factory_run_check.cpp
- [x] T021 [US6] Invented streams of the shapes of w873 (continued, then the retry, then text) and w1565 (retry, then text) give the ruling's results with and without allow_continuation

## Phase 8: The import takes finished answers only (independent reader, lead 2026-12-22)

- [x] T022 [US4] [US6] Tests on the person's way in tests/cli/factory/test_factory_cli_route.cpp: one attempt of the runner per class through `factory record event --kind result --attempt` (safety_stop, safety_retry_limit_reached, safety_retried, limit_reached, truncated, continued, refused_by_model, malformed, timeout, other, rate_limit, spend, an unknown class, no class): refused by name, nothing filed; an accepted second try filed with its mark; `factory record from-cell` before and after acceptance; an unknown class in tests/cli/factory_from_cell.cmake
- [x] T023 [US4] [US6] FR-019 and FR-020: unfinishedAnswer and safetyMark in src/ai/factory/factory_cells.cpp, used by src/orchestration/factory_record.cpp, factory_from_cell.cpp and factory_post.cpp
- [x] T024 docs/cli/README.md: which attempts can be filed, and the mark
- [x] T025 Planted fault: unfinishedAnswer returns "" for a class it does not know; T022 fails for the unknown class; revert after

## Results

Ticked on 2026-12-22 after these results: the 44 tests of 79b9c75c26 (among them core.factory_run, core.factory_interleave, core.factory_reset_wait, cli.factory_reset_wait, test_claude_cli_stream, test_claude_cli_usage_reader, test_factory_panel, test_ai_verbs_gui, cli.factory_post, cli.factory_from_cell) and cli.factory_cli_route on 7b7ccd80e2 (538.48 s). The planted faults were built together on 7b7ccd80e2: with the class check and the safety rule taken out, test_claude_cli_stream, core.factory_run and cli.factory_cli_route failed as they should (T014, T025). T015 stays open until the two governance checks have run.
