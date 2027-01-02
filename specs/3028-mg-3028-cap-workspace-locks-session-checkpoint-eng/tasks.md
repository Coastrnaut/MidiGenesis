# Tasks: Cancel keeps the last playable section and the missing coverage (MG-3028)

**Input**: specs/3028-mg-3028-cap-workspace-locks-session-checkpoint-eng/ (spec, plan, research, data-model, contracts/cancel-stop.md, quickstart)

**Tests**: required (SC-001..SC-005). Feature test regex: `^backlog\.mg_3028\.` (also rerun `^backlog\.cap_0228\.ac02` and `^core\.full_song_standalone$` unchanged)

**Splits**: none; the way in is phase 7 (ruling 580).

## Phase 1: Setup

- [x] T001 Read include/midigenesis/orchestration/full_song_workflow.h (FullSongOptions, TimeStop, RemainingWindow, FullSongReport), src/orchestration/full_song_workflow.cpp (per-job start wrapper ~line 707, time-stop record ~738, review ~769-800, toJson time_stop ~287), include/midigenesis/orchestration/parallel_roles.h (SharedBudget::cancel, JobOutcome::Cancelled, outcome mapping of orch.parallel.cancelled) and tests/core_standalone/time_stop_check.cpp with its registration at tests/workspace/CMakeLists.txt:435-438

## Phase 2: Foundational

- [x] T002 In include/midigenesis/orchestration/full_song_workflow.h add `std::function<bool()> cancelRequested;` to FullSongOptions ("empty = never cancelled (unchanged behaviour); asked before every part, before the time check"), `inline constexpr const char* kCancelStopCritique = "skipped_cancel";`, `using CancelStop = TimeStop;` and `std::optional<CancelStop> cancelStop;` in FullSongReport (comment: JSON cancel_stop only when set)

## Phase 3: User Story 1 - keep the last playable section (P1)

**Independent test**: `backlog.mg_3028.ac01_cancel_keeps_last_playable_section`.

- [x] T003 [US1] In src/orchestration/full_song_workflow.cpp extend the per-job start wrapper: capture `options.cancelRequested`; first, if it is set and has answered true (`CancelCheck`: one thread at a time, the yes is kept), return `Error{"orch.parallel.cancelled", "the compose was cancelled before this part started"}`; then the existing time check unchanged
- [x] T004 [US1] After the stages, beside the MG-1631 block, build `CancelStop` when any window's outcome is `JobOutcome::Cancelled`: complete sections by the time-stop rule (every window Merged or Analysis), `lastCompleteSection` = the last of them (absent when none), `remaining` = the Cancelled windows in plan order with the same stage naming, message "the compose was cancelled; it stopped before the next part"
- [x] T005 [US1] Review: when `report.timeStop` is set keep today's skip; else when `report.cancelStop` is set, or `cancelRequested` is set and returns true once before the review starts, set `critiqueStop = kCancelStopCritique`, detail "the review stage did not run: the compose was cancelled" and report the review progress as skipped exactly as the time-stop branch does; otherwise run the review unchanged
- [x] T006 [US1] In `FullSongReport::toJson` write `cancel_stop` (message, complete_sections, last_complete_section or null, remaining[] with the time_stop keys) only when `cancelStop` is set
- [x] T007 [P] [US1] Create tests/core_standalone/cancel_stop_check.cpp mode `playable`: one worker and a cancel callback that answers true from the first window of section 3 on (counted by window, as time_stop_check counts clock reads); assert section 2 is last playable, sections [1,2] complete (by the test's section numbering), the final draft holds exactly the merged parts, main unchanged, no provider call after the cancel; also a cancel from the very first window: no complete section, `lastCompleteSection` absent, JSON `last_complete_section` null, every window listed in remaining; print `cancel_stop_check: OK playable`

## Phase 4: User Story 2 - missing coverage (P1)

**Independent test**: `backlog.mg_3028.ac01_cancel_lists_missing_coverage`.

- [x] T008 [US2] Mode `missing` in tests/core_standalone/cancel_stop_check.cpp: `remaining` equals exactly the Cancelled windows (section, track, bars, stage, key) in plan order and contains no Merged window; critiqueStop == "skipped_cancel"; a run with no callback yields a report whose toJson equals the uncancelled baseline byte for byte; print `cancel_stop_check: OK missing`

- [x] T013 [US2] Mode `sent` (scripted provider of tests/orchestration/song_outcome): the cancel comes while an unreadable answer is on its way: its repair is sent and kept, nothing else is asked; four workers: no missing part was asked, every other one was, the check is asked by one thread at a time and never after its yes. Registered as `backlog.mg_3028.ac01_cancel_lets_sent_parts_finish`

## Phase 5: Planted rejection

- [x] T009 Mode `planted`: an oracle `cancelRecordHolds(report)` recomputing complete sections, last playable section and remaining from `report.windows`; it rejects three planted records (last playable set to 3, one cancelled window removed from remaining, one merged window added) and accepts the real one; print `cancel_stop_check: OK planted`
- [x] T010 Register in tests/workspace/CMakeLists.txt beside the time-stop test: `mg_test_program(mg_core_tests cancel_stop_check core_standalone/cancel_stop_check.cpp)`, link mg_core, `mg_apply_flags`, and `backlog.mg_3028.ac01_cancel_keeps_last_playable_section` (playable), `backlog.mg_3028.ac01_cancel_lists_missing_coverage` (missing), `backlog.mg_3028.ac01_planted_cancel_record_rejected` (planted), each with PASS_REGULAR_EXPRESSION `cancel_stop_check: OK <mode>`

## Phase 6: Polish

- [x] T011 Add an honesty-reasons entry for the new driver program and core-step-dropped rows if the core filter drops the tests; run the interface-index check (MODE=check, "0 defects")
- [x] T012 Re-configure, build `mg_core_tests` through the build token; run `ctest -R "^backlog\.mg_3028\.|^backlog\.cap_0228\.ac02|^core\.full_song_standalone$"`

## Phase 7: The way in (FR-006, FR-007, FR-008, SC-005; also the way in of MG-1457 AC-3)

- [x] T014 Tests first, in tests/workspace_qt/test_ws_cli_compose_stops.cpp (the command), tests/core_standalone/compose_stop_tool_check.cpp (the tool and the host) and tests/cli/compose/test_compose_stop_path.cpp (the real programs): (1) a compose that is cancelled between two parts ends with a report: cancelled, the draft, the last complete section and every missing part; the exit code isn't 0 [planted: the report calls the song complete]; (2) a compose whose store can't be written any more in a later stage names the stage, the error and every kept draft, and the last draft has the notes that were written [planted: only the error is shown]; (3) after a cancel no request starts, counted by a planted provider [planted: one more part is asked for]; (4) the program is killed after the cancel and the song opened again: the drafts and their notes are there and nothing is sent a second time; (5) a compose that runs to its end has none of the new fields except the parts' states of MG-3020; (6) the host reads the cancel between two parts: another request's cancel changes nothing, other messages keep their order, a half line waits for its rest
- [x] T015 `midigenesis_ws compose` (src/cli_ws/ws_cli.cpp, after group 3): Ctrl+C sets the cancel check; `salvageOnStageFailure` is on; the answer uses the words of the time stop and of `StageFailure::text`. Commit 5a7085ecda has the code for the failed stage
- [x] T016 The compose tool (src/mcp/tools/song_workspace_tools.cpp, after feat/chart4): its cancel sets the cancel check (`LineInput` in src/mcp/protocol/line_input.cpp, used by src/cli_ws/mcp_main.cpp; `cancelAsked` in ServerOptions and ToolContext); `salvageOnStageFailure` is on
- [x] T017 The user path of SC-005 through the real programs, `cli.compose_stop_key`, `cli.compose_stop_kill` and `cli.compose_stop_tool` in tests/cli/compose/test_compose_stop_path.cpp, kept in the gate tier. The planted answer that calls the song complete is a patch that is not run without the owner's approval

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T013 -> T009 -> T010 -> T011 -> T012 -> T014 (red) -> T015, T016 -> T017.

## Parallel opportunities

T007 (new test file) can be drafted beside T003-T006 (source). T015 and T016 are in different files.

## Implementation strategy

MVP: US1 and US2 together (one acceptance sentence), then the planted oracle, then the way in: without it no person can cancel, and the feature is not recorded.

## Phase 8: Convergence

- [x] T018 Say in the first line of the text of `midigenesis_ws compose` that the compose was cancelled also when only the review was cancelled (src/cli_ws/ws_cli.cpp), with a test in `cancelBeforeTheReview` of tests/workspace_qt/test_ws_cli_compose_stops.cpp [red: the text begins as for a finished compose] per FR-006 (partial)

## Phase 9: After the outside reading of 2026-12-31

- [x] T019 A cancel after the review has begun (FR-004, FR-006, SC-006): `CritiqueLoopConfig::cancelRequested` in src/orchestration/durable_critique.cpp, `kCancelDuringCritique` in src/orchestration/full_song_workflow.cpp, `composeCancelled` in src/orchestration/song_outcome.cpp; tests first: mode `review` of tests/core_standalone/cancel_stop_check.cpp and `cancelDuringTheReview` of tests/workspace_qt/test_ws_cli_compose_stops.cpp
- [x] T020 The tool names the last complete section in its text and returns `cancel_stop` (FR-006): src/mcp/tools/song_workspace_tools.cpp; test first in tests/core_standalone/compose_stop_tool_check.cpp
- [x] T021 A part with nothing to write is never missing (FR-003, SC-002): the two stop checks in src/orchestration/full_song_workflow.cpp; test first: mode `nothing` of tests/core_standalone/cancel_stop_check.cpp
