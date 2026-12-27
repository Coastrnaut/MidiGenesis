# Tasks: An output or tool-step limit stop keeps the last verified draft, with its reason (MG-3357)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/limit-stop.md](contracts/limit-stop.md)
**Tests**: requested by the spec (SC-001..SC-004).

CTest regex: `^(core\.limit_stop|cli\.ws_history_limit_stop|backlog\.cap_0228\.ac02_time_stop_keeps_last_section|backlog\.cx016_0216\.ac01_stage_progress_and_time|cli\.compose_locked|regress\..*)$`
Planted faults: "no draft" (the record names no draft, or one that does not open after reopen) and "edits lost" (the
final draft lacks a kept window's notes); each makes `core.limit_stop` fail.

## Phase 1: Setup

- [ ] T001 Read the time-stop block, the final-draft block and FullSongReport::toJson in src/orchestration/full_song_workflow.cpp, WindowAttempt in include/midigenesis/orchestration/full_song_workflow.h, the MG-380 named-version event writer in src/workspace/service.cpp, cmdHistory and the compose output in src/cli_ws/ws_cli.cpp, and tests/core_standalone/time_stop_check.cpp (its counting clock and one worker).

## Phase 2: Foundational

- [ ] T002 Add `UnfinishedWindow` (RemainingWindow fields plus `reason` "`output_limit` | `tool_step_limit`"), `LimitStop` {message, branch, revision, hash, keptWindows, unfinished} and `std::optional<LimitStop> limitStop` in FullSongReport (include/midigenesis/orchestration/full_song_workflow.h).
- [ ] T003 Add `WorkspaceService::recordComposeLimitStop(const RevisionId&, const Json& payload)` in include/midigenesis/workspace/service.h and src/workspace/service.cpp: one append-only event, kind `compose.limit_stop`, subject the revision, payload at most 16 KiB (the `unfinished` list cut from the end to fit, `unfinished_dropped` counting the cut entries); and a reader `composeLimitStops(revision)` returning the newest payload.

## Phase 3: User Story 1 - output-limit stop reported and kept across reopen (P1)

**Independent test**: SC-001.

- [ ] T004 [US1] In src/orchestration/full_song_workflow.cpp, after the stages and the time-stop block: for each window not merged whose last attempt failed with `provider.max_tokens` or `tool.arguments_truncated` (reason `output_limit`) or has `stoppedAtToolLimit` (reason `tool_step_limit`), and that is not in `time_stop.remaining`, add an UnfinishedWindow in plan order; when any, fill LimitStop with the final draft (branch, revision, hash before review), the merged count and the data-model message; call recordComposeLimitStop before returning the report and return its error. Write `limit_stop` in toJson only when set.
- [ ] T005 [US1] In src/cli_ws/ws_cli.cpp: compose JSON `limit_stop: true` when set, text the message and one line per part "section S, TRACK, bars A-B (STAGE): REASON"; exit codes unchanged. cmdHistory: for each listed revision with a `compose.limit_stop` event, JSON field `limit_stop` (the newest payload) and the text line "  stopped: <reasons> (<n> unfinished parts); last verified draft <hash12>".
- [ ] T006 [US1] Create tests/core_standalone/limit_stop_check.cpp (Qt-free, mocks through `toolLoopRunner`, one worker): the reference study with the first rhythm-stage window stopping at the output limit; assert the record, then open a new service on the same folder and read the event; the final draft opens and holds every other window's notes. Planted fault "no draft": a record with an empty draft or a hash that does not open is rejected by the case's own check. A second run with one critique round: the review runs and `last_verified_draft` equals the pre-review final draft. Leave the folder for the CLI test.
- [ ] T007 [US1] Register `core.limit_stop` in tests/workspace/CMakeLists.txt beside time_stop_check (FIXTURES_SETUP limit_stop_ws, PASS_REGULAR_EXPRESSION "limit_stop_check: OK", TIMEOUT 600) and `cli.ws_history_limit_stop` in tests/cli/CMakeLists.txt (FIXTURES_REQUIRED limit_stop_ws): history `--json` has `limit_stop` on the final revision; text has the "stopped:" line.

## Phase 4: User Story 2 - tool-step limit keeps written parts (P1)

**Independent test**: SC-002.

- [ ] T008 [US2] In limit_stop_check.cpp: three windows of one track in plan order; the mock accepts the first two and makes the third reach the tool-step limit; assert both kept windows' notes are in the final draft and the third is listed with reason `tool_step_limit`. Planted fault "edits lost": removing a kept window's notes from the compared draft makes the check fail.

## Phase 5: Polish

- [ ] T009 Byte identity and the failure path (FR-005, SC-004, Clarifications Q2): in limit_stop_check.cpp a run without any limit stop has no `limit_stop` key, no `compose.limit_stop` event and history output equal to the same history read before the feature's code ran on that branch; a run over a store wrapper whose appendEvent fails returns that workspace error, and the drafts written before it still open; MG-1631's test, `cli.compose_locked` and `regress.*` stay green.
- [ ] T010 Run `ctest -N -R` with the regex above (not empty), then the regex through the test token; record both planted-fault lines.

## Dependencies

T001 → T002/T003 → T004 → T005 → T006/T007 → T008 → T009 → T010.
