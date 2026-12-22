# Tasks: The studio keeps a complete Claude Code reply (MG-4067)

**Input**: specs/4067-mg-4067-cli-complete-reply-kept/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: requested (FR-006: through the studio route with the fake stand-in, planted fault).

## Phase 1: Setup

- [X] T001 Confirm the fault at src/qt/claude_cli_provider.cpp:85-90 and src/qt/cli_studio_route.cpp:549-560 (research R1)

## Phase 2: Foundational

- [X] T002 In include/midigenesis/qt/claude_cli.h declare on ClaudeCodeCliProvider `lastKeptReply()` (the text of a complete reply kept unused after Cancel, "" otherwise) and `lastRawStream()` (the raw standard output of the last started run); in include/midigenesis/qt/cli_studio_route.h add `QString streamPath` to CliSendOutcome

## Phase 3: User Story 1 - complete reply kept after the limit (P1)

- [X] T003 [US1] In src/qt/claude_cli_provider.cpp `send`: when the invoker set a failure and the run ended at the idle or wall limit and `stream.sawResult && stream.response.ok`, return `stream.response` (ok) instead of the failure; record `reply_kept: complete_after_end` in the cell record (`cliCellRecordJson`, only when set); keep `r.out` as the last raw stream
- [X] T004 [US1] In src/qt/cli_studio_route.cpp: copy the cell record's `reply_kept` into the call record (one small function of its own)
- [X] T005 [US1] Test tests/qt/test_claude_cli_mg4067_reply_kept.cpp slot `completeReplyKept`: fake `hang` with success.jsonl, idle limit 1 s: ok, the fixture text, reply file present, call record `run_end` idle_timeout and `reply_kept` complete_after_end, 1 start; register `backlog.mg4067.ac01_complete_reply_kept` in tests/qt/CMakeLists.txt

## Phase 4: User Story 2 - Cancel after the result keeps the reply unused (P2)

- [X] T006 [US2] In src/qt/claude_cli_provider.cpp: on Cancel after a complete successful result return the cancel failure as today, keep the text as `lastKeptReply`, record `reply_kept: unused_after_cancel`
- [X] T007 [US2] In src/qt/cli_studio_route.cpp (the same small function): write a kept-unused reply into the call's reply file (`replyPath` set)
- [X] T008 [US2] Test slot `cancelKeepsUnused`: hang with success.jsonl, Cancel after the start: not ok, cancelled, reply file with the fixture text, `unused_after_cancel`, 1 start; hang with truncated.jsonl and Cancel: a plain cancel, no reply file; register `backlog.mg4067.ac02_cancel_keeps_unused`

## Phase 5: User Story 3 - cut off before the result: failure, stream saved (P3)

- [X] T009 [US3] In src/qt/cli_studio_route.cpp (the same small function): for a started send whose response is not ok, write the provider's raw stream to `replies/call-N.stream.jsonl` in the provider folder, set `streamPath`, record `stream_path` (relative)
- [X] T010 [US3] Test slot `cutOffSavesStream`: hang with truncated.jsonl, idle limit 1 s: failure `cli.idle_timeout`, stream file holding the fixture's lines, no reply file, 1 start; register `backlog.mg4067.ac03_cut_off_saves_stream`

## Phase 6: Polish

- [X] T011 Planted fault (the empty failure as before T003): ac01 fails; restore (done: batch P's targeted run on d6683734a2 catches the 4067 plant)
- [X] T012 Build mg_qt_tests and mg_core_tests (-DSLOTS=6) and run `^backlog\.mg4067\.` plus `^test_claude_cli` (the existing CLI tests) (done: batch P's targeted run and plants on d6683734a2, the lead's report: the tests pass and the planted fault is caught)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005; T006/T007 -> T008; T009 -> T010; T011 -> T012. All route changes are in one function.

## Strategy

MVP is US1. US2 and US3 share the route function and the test file.
