# Tasks: A safety stop by Claude is named and never sent again unchanged (MG-4119)

**Input**: Design documents from `specs/4119-mg-4119-cli-safety-stop-named/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/safety-stop.md, quickstart.md

**Tests**: requested (tests first, made-up fixtures only, fakes only).

## Phase 1: Setup

- [X] T001 (met: tests/fixtures/claude_cli/README.md:30-36 and the four safety_stop files beside it, judged by the independent reader 2026-12-23) Write made-up fixtures in tests/fixtures/claude_cli/: safety_stop.jsonl (init, thinking-only assistant, notice, retry user line with "isSynthetic": true and "refusal_retry": true, system "model_refusal_no_fallback" with "api_refusal_category": "fake_category", a "<synthetic>" assistant with stop_reason "refusal", a result with is_error true, subtype success, stop_reason "refusal", terminal_reason "api_error", safety_stops 2), safety_stop_text.jsonl (the same with model text in the first assistant message), safety_stop_bare.jsonl (only the result, no system event and no retry line), safety_stop_retry_ok.jsonl (retry line then a good final answer, is_error false); name them in tests/fixtures/claude_cli/README.md

## Phase 2: Foundational (tests first)

- [X] T002 [P] (met: tests/qt/test_claude_cli_stream.cpp:263-301 and 321-330, test_claude_cli_stream passed, judged by the independent reader 2026-12-23) Reader cases in tests/qt/test_claude_cli_stream.cpp: each safety fixture gives cli.safety_stop (not ok, not retryable) with the block of data-model.md ("category" fake_category, else "unknown"; "terminal_reason" or empty; "safety_stops" 2 or null; "retries"), safety_stop_retry_ok gives ok with refusal_retries 1, model_swap.jsonl still gives cli.model_swap, cliSyntheticUserLine is false for the retry line and true for an ordinary synthetic line
- [X] T003 [P] (met: tests/core_standalone/factory_run_check.cpp:1215-1252, the interleave case in factory_interleave_check.cpp:349-371; core.factory_run and core.factory_interleave passed, judged by the independent reader 2026-12-23) Factory cases in tests/core_standalone/factory_run_check.cpp: three cells with the middle one stopped (cells 1 and 3 sent, no halt, cell 2 held, class safety_stop, code cli.safety_stop, the contract's next step); two stopped cells in a row then a good one (no factory.repeated_error); safety_stop_text keeps reply.txt with text_kept and incomplete true and no joined.txt; with and without allow_continuation the class is safety_stop, not continued; the same in an interleave of two runs

## Phase 3: User Story 1 - A safety stop is named (P1)

**Independent test**: T002 passes.

- [X] T004 [US1] (met: include/midigenesis/ai/claude_cli.h:188-193, judged by the independent reader 2026-12-23) Add the safety fields to CliStreamRecord in include/midigenesis/ai/claude_cli.h (category, stop_reason, terminal_reason, safety_stops optional, retries, refusalRetries)
- [X] T005 [US1] (met: src/ai/provider/claude_cli_stream.cpp:203-214, 310-312, 331-337, 416-420, 499-512, judged by the independent reader 2026-12-23) In src/ai/provider/claude_cli_stream.cpp: cliSyntheticUserLine returns false when "refusal_retry" is true; parseCliStream counts retry lines, reads the system event's api_refusal_category, and after the usage-limit rule returns cli.safety_stop (FailureKind::Refusal, retryable false) with the contract's message when the result has is_error true and stop_reason "refusal"; streamRecordJson writes "safety_stop" and "refusal_retries"

## Phase 4: User Story 2 and 3 - Never sent again, not an unknown error, not a continuation (P1)

**Independent test**: T003 and T007 pass.

- [X] T006 [US2] (met: src/ai/factory/factory_run.cpp:957-986 and 1008-1034, judged by the independent reader 2026-12-23) In src/ai/factory/factory_run.cpp: classify returns {"safety_stop","held","",<next step>} for code cli.safety_stop before the continuation and output-limit branches; the record gets the safety_stop block (from the stream record) with text_kept and incomplete; text that came is kept by keepReply; no join; no halt; errorKey stays empty
- [X] T007 [P] [US2] (met: tests/cli/factory/test_factory_cli_route.cpp:473-488, and for the second run, the old record and the other model tests/core_standalone/factory_run_check.cpp:1232-1240 and 1253-1282; cli.factory_cli_route and core.factory_run passed, judged by the independent reader 2026-12-23) CLI cases in tests/cli/factory/test_factory_cli_route.cpp: factory run with the fake on safety_stop.jsonl holds the cell; a second factory run sends nothing; factory rerun --cell N is refused with factory.safety_stop_unchanged and zero sends, before consent; an old record written by hand with code cli.model_swap beside a copy of the made-up stream is refused too, and its record bytes are unchanged; factory status names it "a safety stop recorded under an older name"; a model_swap record with a really other model is not named; factory post on the kept reply is refused with factory.reply_incomplete
- [X] T008 [US2] (met: src/ai/factory/factory_run.cpp:656-659, safetyStopOf in factory_cells.cpp:199-212, judged by the independent reader 2026-12-23) In src/ai/factory/factory_run.cpp: a function that decides "last attempt is a safety stop" by record code and by the stream (contract rule 4), used by rerun before consent to refuse with factory.safety_stop_unchanged and the contract's words
- [X] T009 [US3] (met: src/ai/factory/factory_join.cpp:595-600, src/qt/claude_cli.cpp:303 calls the same function, judged by the independent reader 2026-12-23) In src/ai/factory/factory_join.cpp: streamFacts uses cliSyntheticUserLine, so the retry line marks no cut and gives no synthetic_message sign; src/qt/claude_cli.cpp needs no change (it calls the same function), checked by reading

## Phase 5: User Story 4 and 5 - Text kept, status, studio (P2, P3)

- [X] T010 [US4] (met: src/orchestration/factory_post.cpp:705-708, judged by the independent reader 2026-12-23) In src/orchestration/factory_post.cpp: class safety_stop is refused with factory.reply_incomplete
- [X] T011 [US5] (met: the status code is in src/ai/factory/factory_run.cpp:583-594, checked in tests/core_standalone/factory_run_check.cpp:1240-1242 and 1272-1281, judged by the independent reader 2026-12-23) In src/ai/factory/factory_cells.cpp (status): a held cell of class safety_stop counts as refused and is named "stopped by Claude's safety check" with its next step; old records of contract rule 4 are named "a safety stop recorded under an older name (CODE)"; no file is written
- [X] T012 [P] [US5] (met: tests/gui/test_ai_verbs_gui.cpp:294-316, test_ai_verbs_gui passed, judged by the independent reader 2026-12-23) Studio case in tests/gui/test_ai_verbs_gui.cpp: a transport answering failureCode cli.safety_stop leaves the send control disabled and the status names the code and the words; nothing is written

## Phase 5b: User Story 6 - Claude Code's own second try (P2)

- [X] T016 [P] [US6] (met: tests/core_standalone/factory_run_check.cpp:1283-1322, tests/cli/factory/test_factory_cli_route.cpp:489-503; core.factory_run and cli.factory_cli_route passed, judged by the independent reader 2026-12-23) Tests: safety_stop_retry_ok through factory run (held, class safety_retried, reply.txt kept, retries 1) in tests/core_standalone/factory_run_check.cpp; post refused before acceptance, accept-retry with a wrong sha256 refused, with the right one acceptance.json written and post accepted, in tests/cli/factory/test_factory_cli_route.cpp
- [X] T017 [US6] (met: src/ai/factory/factory_run.cpp:984 and 1024-1034, factory_cells.cpp:179-191 and 246-251, include/midigenesis/ai/factory.h:166, judged by the independent reader 2026-12-23) In src/ai/factory/factory_run.cpp: classify an ok answer with refusalRetries > 0 as {"safety_retried","held"} before the continuation rules, keep reply.txt, write the safety_stop block; in src/ai/factory/factory_cells.cpp: acceptRetry (FR-015) and the accepted state in withAcceptedJoin and status; include/midigenesis/ai/factory.h declares acceptRetry
- [X] T018 [US6] (met: the verb and its help are in src/cli/factory_batch_cli.cpp:53 and 346-350, not in factory_cli.cpp; src/orchestration/factory_post.cpp:709-711, judged by the independent reader 2026-12-23) The CLI verb `factory accept-retry` in src/cli/factory_cli.cpp (and its help), and in src/orchestration/factory_post.cpp refuse class safety_retried without acceptance with factory.safety_retry_unaccepted

## Phase 6: Polish

- [X] T013 (met: docs/cli/README.md:749-767, judged by the independent reader 2026-12-23) docs/cli/README.md: the code cli.safety_stop, class safety_stop, factory.safety_stop_unchanged, the old-name note and that the retry line is no continuation
- [X] T014 (met: C:/GIT/MidiGenesis-tmp/mg4119-logs/planted-ctest.log:8-44, test_claude_cli_stream and core.factory_run failed as named; reverted, both pass again, judged by the independent reader 2026-12-23) Planted faults (one rebuild): the safety rule moved after the unknown-error rule (T002 and T003 fail), the retry line counted as a continuation (T003 fails without allow_continuation); revert after
- [X] T015 (met: test_claude_cli_stream, core.factory_run, core.factory_interleave, cli.factory_cli_route, cli.factory_from_cell, test_ai_verbs_gui, the other factory, claude_cli and studio tests, governance.interface_index and governance.r6_test_honesty passed in the gate on 5a4c65af3e; log in .autonomy/evidence/MG-1807/20261223T064613Z, judged by the independent reader 2026-12-23) Targeted tests of cycle-time rule 2 with logs: the feature's tests, the factory, claude_cli and studio suites, governance.interface_index and governance.r6_test_honesty

## Dependencies

T001 before T002/T003/T007/T012; T004 before T005; T005 before T006, T008, T009; T006 before T010, T011; T014 and T015 last.

## Parallel examples

T002, T003, T007 and T012 touch different test files and can be written together after T001.

## Implementation strategy

MVP is US1 plus US2 (named and never sent again); US3 to US5 follow in the same build. The MG-4047 correction on this
branch has its own tasks in specs/4047-mg-4047-cli-limit-wordings/tasks.md, Phase 10 (FR-017).

## Phase 7: Research's ruling and the real cases (lead 2026-12-22)

- [X] T019 [US6] (met: tests/core_standalone/factory_run_check.cpp:1283-1307, tests/cli/factory/test_factory_cli_route.cpp:489-503; core.factory_run and cli.factory_cli_route passed, judged by the independent reader 2026-12-23) Case fixtures and checks per FR-017: no continuation allowed held, allowed without text an answer with a mark, text before the stop held; safety_stopped count and bench mark, in tests/core_standalone/factory_run_check.cpp and tests/cli/factory/test_factory_cli_route.cpp
- [X] T020 [US6] (met: src/ai/factory/factory_run.cpp:986 and 1035-1045, src/orchestration/factory_post.cpp:705-708, tests/core_standalone/factory_run_check.cpp:1375-1392; core.factory_run passed, judged by the independent reader 2026-12-23) A second try that reaches the output maximum is held with both reasons per FR-018, in src/ai/factory/factory_run.cpp, src/orchestration/factory_post.cpp, with an invented stream of the shape of w471 in tests/core_standalone/factory_run_check.cpp
- [X] T021 [US6] (met: tests/core_standalone/factory_run_check.cpp:1283-1299 and 1394-1407; core.factory_run passed, judged by the independent reader 2026-12-23) Invented streams of the shapes of w873 (continued, then the retry, then text) and w1565 (retry, then text) give the ruling's results with and without allow_continuation

## Phase 8: The import takes finished answers only (independent reader, lead 2026-12-22)

- [X] T022 [US4] [US6] (met: tests/cli/factory/test_factory_cli_route.cpp:611-673 and 810-836, tests/cli/factory_from_cell.cmake:143-144; cli.factory_cli_route and cli.factory_from_cell passed, judged by the independent reader 2026-12-23) Tests on the person's way in tests/cli/factory/test_factory_cli_route.cpp: one attempt of the runner per class through `factory record event --kind result --attempt` (safety_stop, safety_retry_limit_reached, safety_retried, limit_reached, truncated, continued, refused_by_model, malformed, timeout, other, rate_limit, spend, an unknown class, no class): refused by name, nothing filed; an accepted second try filed with its mark; `factory record from-cell` before and after acceptance; an unknown class in tests/cli/factory_from_cell.cmake
- [X] T023 [US4] [US6] (met: src/ai/factory/factory_cells.cpp:215-251, factory_record.cpp:654 and 677, factory_from_cell.cpp:110 and 306, factory_post.cpp:705, judged by the independent reader 2026-12-23) FR-019 and FR-020: unfinishedAnswer and safetyMark in src/ai/factory/factory_cells.cpp, used by src/orchestration/factory_record.cpp, factory_from_cell.cpp and factory_post.cpp
- [X] T024 (met: docs/cli/README.md:762-764 and 2765-2768, judged by the independent reader 2026-12-23) docs/cli/README.md: which attempts can be filed, and the mark
- [x] T025 Planted fault: unfinishedAnswer returns "" for a class it does not know; T022 fails for the unknown class; revert after

## Results

Planted fault of T025, 2026-12-23, on main's code 5a4c65af3e, whose gate had passed without the patch (.autonomy/evidence/MG-1807/20261223T064613Z). Four independent faults were in this one build (3910, 3911, 3912, 4119); log C:/GIT/MidiGenesis-tmp/mg4119-logs/planted-main-ctest.log, patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-4119-T025.patch: with an unknown class counted as finished, cli.factory_cli_route failed with "a_new_class: refused by name, nothing is filed" and "a class that is not known is not built either", and cli.factory_from_cell took the attempt of class a_new_class (expected exit 5, got 0). Three more classes without a sentence of their own (other, rate_limit, spend) lost their name in the refusal. The unplanted tests passed in the gate.
