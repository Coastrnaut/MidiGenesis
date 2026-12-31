# Tasks: Cancel keeps the last playable section and the missing coverage (MG-3028)

**Input**: specs/3028-mg-3028-cap-workspace-locks-session-checkpoint-eng/ (spec, plan, research, data-model, contracts/cancel-stop.md, quickstart)

**Tests**: required (SC-001..SC-003). Feature test regex: `^backlog\.mg_3028\.` (also rerun `^backlog\.cap_0228\.ac02` and `^core\.full_song_standalone$` unchanged)

**Splits**: `compose-keeps-finished-parts` (MG id to come): nothing sets the check yet.

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/orchestration/full_song_workflow.h (FullSongOptions, TimeStop, RemainingWindow, FullSongReport), src/orchestration/full_song_workflow.cpp (per-job start wrapper ~line 707, time-stop record ~738, review ~769-800, toJson time_stop ~287), include/midigenesis/orchestration/parallel_roles.h (SharedBudget::cancel, JobOutcome::Cancelled, outcome mapping of orch.parallel.cancelled) and tests/core_standalone/time_stop_check.cpp with its registration at tests/workspace/CMakeLists.txt:435-438

## Phase 2: Foundational

- [ ] T002 In include/midigenesis/orchestration/full_song_workflow.h add `std::function<bool()> cancelRequested;` to FullSongOptions ("empty = never cancelled (unchanged behaviour); asked before every part, before the time check"), `inline constexpr const char* kCancelStopCritique = "skipped_cancel";`, `using CancelStop = TimeStop;` and `std::optional<CancelStop> cancelStop;` in FullSongReport (comment: JSON cancel_stop only when set)

## Phase 3: User Story 1 - keep the last playable section (P1)

**Independent test**: `backlog.mg_3028.ac01_cancel_keeps_last_playable_section`.

- [ ] T003 [US1] In src/orchestration/full_song_workflow.cpp extend the per-job start wrapper: capture `options.cancelRequested`; first, if it is set and has answered true (`CancelCheck`: one thread at a time, the yes is kept), return `Error{"orch.parallel.cancelled", "the compose was cancelled before this part started"}`; then the existing time check unchanged
- [ ] T004 [US1] After the stages, beside the MG-1631 block, build `CancelStop` when any window's outcome is `JobOutcome::Cancelled`: complete sections by the time-stop rule (every window Merged or Analysis), `lastCompleteSection` = the last of them (absent when none), `remaining` = the Cancelled windows in plan order with the same stage naming, message "the compose was cancelled; it stopped before the next part"
- [ ] T005 [US1] Review: when `report.timeStop` is set keep today's skip; else when `report.cancelStop` is set, or `cancelRequested` is set and returns true once before the review starts, set `critiqueStop = kCancelStopCritique`, detail "the review stage did not run: the compose was cancelled" and report the review progress as skipped exactly as the time-stop branch does; otherwise run the review unchanged
- [ ] T006 [US1] In `FullSongReport::toJson` write `cancel_stop` (message, complete_sections, last_complete_section or null, remaining[] with the time_stop keys) only when `cancelStop` is set
- [ ] T007 [P] [US1] Create tests/core_standalone/cancel_stop_check.cpp mode `playable`: one worker and a cancel callback that answers true from the first window of section 3 on (counted by window, as time_stop_check counts clock reads); assert section 2 is last playable, sections [1,2] complete (by the test's section numbering), the final draft holds exactly the merged parts, main unchanged, no provider call after the cancel; also a cancel from the very first window: no complete section, `lastCompleteSection` absent, JSON `last_complete_section` null, every window listed in remaining; print `cancel_stop_check: OK playable`

## Phase 4: User Story 2 - missing coverage (P1)

**Independent test**: `backlog.mg_3028.ac01_cancel_lists_missing_coverage`.

- [ ] T008 [US2] Mode `missing` in tests/core_standalone/cancel_stop_check.cpp: `remaining` equals exactly the Cancelled windows (section, track, bars, stage, key) in plan order and contains no Merged window; critiqueStop == "skipped_cancel"; a run with no callback yields a report whose toJson equals the uncancelled baseline byte for byte; print `cancel_stop_check: OK missing`

- [ ] T013 [US2] Mode `sent` (scripted provider of tests/orchestration/song_outcome): the cancel comes while an unreadable answer is on its way: its repair is sent and kept, nothing else is asked; four workers: no missing part was asked, every other one was, the check is asked by one thread at a time and never after its yes. Registered as `backlog.mg_3028.ac01_cancel_lets_sent_parts_finish`

## Phase 5: Planted rejection

- [ ] T009 Mode `planted`: an oracle `cancelRecordHolds(report)` recomputing complete sections, last playable section and remaining from `report.windows`; it rejects three planted records (last playable set to 3, one cancelled window removed from remaining, one merged window added) and accepts the real one; print `cancel_stop_check: OK planted`
- [ ] T010 Register in tests/workspace/CMakeLists.txt beside the time-stop test: `mg_test_program(mg_core_tests cancel_stop_check core_standalone/cancel_stop_check.cpp)`, link mg_core, `mg_apply_flags`, and `backlog.mg_3028.ac01_cancel_keeps_last_playable_section` (playable), `backlog.mg_3028.ac01_cancel_lists_missing_coverage` (missing), `backlog.mg_3028.ac01_planted_cancel_record_rejected` (planted), each with PASS_REGULAR_EXPRESSION `cancel_stop_check: OK <mode>`

## Phase 6: Polish

- [ ] T011 Add an honesty-reasons entry for the new driver program and core-step-dropped rows if the core filter drops the tests; run the interface-index check (MODE=check, "0 defects")
- [ ] T012 Re-configure, build `mg_core_tests` through the build token; run `ctest -R "^backlog\.mg_3028\.|^backlog\.cap_0228\.ac02|^core\.full_song_standalone$"`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012.

## Parallel opportunities

T007 (new test file) can be drafted beside T003-T006 (source).

## Implementation strategy

MVP: US1 and US2 together (one acceptance sentence), then the planted oracle.
