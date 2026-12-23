# Implementation Plan: An output or tool-step limit stop keeps the last verified draft, with its reason (MG-3357)

**Branch**: `feat/spec-ahead-9` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The full-song workflow already keeps every window that passed. It now names an output-limit or tool-step-limit stop:
a `limit_stop` record in the report (beside MG-1631's `time_stop`), stored as a workspace event
`compose.limit_stop` on the final compose revision, and shown by `midigenesis_ws history`.

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: include/midigenesis/orchestration/full_song_workflow.h (FullSongReport, WindowAttempt with
`stoppedAtToolLimit` and `failureCode`), src/orchestration/full_song_workflow.cpp (time-stop block and final draft,
lines ~736-766 on main; FullSongReport::toJson ~287), include/midigenesis/workspace/service.h and
src/workspace/service.cpp (an event writer like the MG-380 named-version events), src/cli_ws/ws_cli.cpp (cmdHistory
line 360; compose output ~2090)
**Testing**: new `core.limit_stop` and `cli.ws_history_limit_stop`; `core.limit_stop` (tests/core_standalone/limit_stop_check.cpp, registered in tests/workspace/CMakeLists.txt
beside MG-1631's time_stop_check), mock providers through `toolLoopRunner`, one worker; existing MG-1631 and history tests
**Constraints**: mg_core stays Qt-free; no provider is contacted (mocks); bytes unchanged without a limit stop

## Constitution Check

- Durability (Round 3 rules): the stop is stored before the report is shown; drafts already saved stay saved (pass).
- No automatic resend: nothing is retried after a limit stop (pass).
- Honest reporting: the stop is never silent (pass). Qt-free core (pass).

## Design

| Piece | File | Change |
|-------|------|--------|
| Record | full_song_workflow.h | `struct LimitStop {message; branch, revision, hash; keptWindows; std::vector<UnfinishedWindow> unfinished}` with UnfinishedWindow = RemainingWindow + `reason`; `std::optional<LimitStop> limitStop` in FullSongReport |
| Detection | full_song_workflow.cpp | after the stages, for each window not merged whose last attempt has `stoppedAtToolLimit` (reason `tool_step_limit`) or a failure at the output limit (`provider.max_tokens`, `tool.arguments_truncated`; reason `output_limit`), add an unfinished entry; windows in `time_stop.remaining` are not repeated |
| Report | full_song_workflow.cpp toJson | `limit_stop` only when set (other reports keep their bytes) |
| Event | service.h/.cpp | `recordComposeLimitStop(revision, payload)`: one event `compose.limit_stop`, subject the final revision, payload the record JSON (<= 16 KiB; the unfinished list is cut to fit with `unfinished_dropped`); called before the report is returned; its error is returned |
| History | ws_cli.cpp cmdHistory | JSON: `limit_stop` on the entry whose revision is the subject of such an event (newest event); text: one extra line "  stopped: <reasons> (<n> unfinished parts); last verified draft <hash12>" |
| Compose output | ws_cli.cpp | JSON `limit_stop: true` like `time_stop`; text: the record's message and the unfinished list; exit codes unchanged |
| Test | tests/core_standalone/limit_stop_check.cpp, tests/workspace/CMakeLists.txt | `core.limit_stop`: output-limit window (record, reopen through a new service on the same folder), two kept windows then the tool-step limit (notes kept, third listed), no-limit run byte-identical, planted faults "no draft" and "edits lost"; it leaves its workspace folder as a CTest fixture |
| CLI test | tests/cli/CMakeLists.txt | `cli.ws_history_limit_stop` (FIXTURES_REQUIRED on `core.limit_stop`): `midigenesis_ws history DIR --branch <final> --json` shows `limit_stop`; the text form shows the "stopped:" line; the history of a branch without the event is byte-identical to a stored expectation |

Test regex: `^(core\.limit_stop|cli\.ws_history_limit_stop|backlog\.cap_0228\.ac02_time_stop_keeps_last_section|backlog\.cx016_0216\.ac01_stage_progress_and_time|cli\.compose_locked|regress\..*)$`.

## Complexity Tracking

About 3 h; if it runs over, split the history line (FR-004) into its own id.
