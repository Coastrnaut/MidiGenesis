# Tasks: Run timeline with the earliest cascading failure (MG-3034)

**Input**: specs/3034-mg-3034-cap-workspace-locks-run-timeline-eng/ (spec, plan, research, data-model, contracts/run-timeline.md, quickstart)

**Tests**: required (SC-001..SC-003). Feature test regex: `^backlog\.mg_3034\.` (also rerun `^cli\.compose` unchanged)

**Splits**: none.

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/orchestration/fullsong_records.h and src/orchestration/fullsong_records.cpp (`windowClass` ~line 250, `windowAccepted`), include/midigenesis/orchestration/full_song_workflow.h (StudyWindow, WindowReport, TaskKind), the TaskKind-to-stage naming in src/orchestration/full_song_workflow.cpp (~line 746), and the compose output in src/cli_ws/ws_cli.cpp (~2058-2080)

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/orchestration/run_timeline.h with `TimelineEntry`, `Cascade`, `RunTimeline`, `runTimeline`, `runTimelineJson` (schema "mg.run_timeline/1") and `runTimelineLine` per contracts/run-timeline.md (position "1-based run position among all windows"; mark "rejected | stopped"; chain ">= 2")

## Phase 3: User Story 1 - rejected and stopped parts in run order (P1)

**Independent test**: `backlog.mg_3034.ac01_rejected_and_stopped_listed`.

- [ ] T003 [US1] Create src/orchestration/run_timeline.cpp: order the windows by `windowRunOrder` (full_song_workflow.h, the workflow's own stages and batches), keep `!windowAccepted(w)`, mark rejected when `windowClass(w)` is conflict, rejected_answer, truncated, refused or loop_limit and stopped otherwise; fill counts
- [ ] T004 [P] [US1] Create tests/core_standalone/run_timeline_check.cpp mode `listed`: the planted 12-window run of spec US1 (parts 1, 2, 4-6 accepted; part 3 rejected_answer; parts 7-12 not_sent with a spend refusal code), built as WindowReports with their windows; the timeline holds exactly positions 3 and 7-12 with the right marks; an empty input gives an empty timeline and no cascade; print `run_timeline_check: OK listed`

## Phase 4: User Story 2 - earliest cascading failure (P1)

**Independent test**: `backlog.mg_3034.ac01_earliest_cascading_failure`.

- [ ] T005 [US2] In src/orchestration/run_timeline.cpp compute the cascade: the longest run-order suffix of not-accepted windows; when its length >= 2 set `cascade` to its first entry with chain and after = chain - 1; implement `runTimelineJson` and `runTimelineLine` with the contract's wording
- [ ] T006 [US2] Mode `cascade`: in the planted run the cascade starts at position 7 with chain 6 and after 5; a run whose last window is accepted, and a run with a single trailing failure, have no cascade; a run stopped from the first window cascades from position 1; a mixed chain (rejected then stopped across two stages) starts at its first entry; print `run_timeline_check: OK cascade`
- [ ] T007 [US2] In src/cli_ws/ws_cli.cpp after `runFullSongWorkflow`, build `runTimeline(rep.windows)`; when it has entries add `j["run_timeline"] = runTimelineJson(...)` to the JSON output and print `runTimelineLine(...)` in the text output; otherwise change nothing

## Phase 5: Planted rejection

- [ ] T008 Mode `planted`: an oracle `timelineHolds(timeline, windows)` recomputing from the windows; it rejects four planted timelines (entry 3 removed, entry 7 marked rejected, cascade at 3, cascade at 8) and accepts the real one; print `run_timeline_check: OK planted`
- [ ] T009 Register in tests/workspace/CMakeLists.txt beside the full-song tests: `mg_test_program(mg_core_tests run_timeline_check core_standalone/run_timeline_check.cpp)`, link mg_core, `mg_apply_flags`, and `backlog.mg_3034.ac01_rejected_and_stopped_listed` (listed), `backlog.mg_3034.ac01_earliest_cascading_failure` (cascade), `backlog.mg_3034.ac01_planted_timeline_rejected` (planted), each with PASS_REGULAR_EXPRESSION `run_timeline_check: OK <mode>`
- [ ] T010 Create tests/cli/compose_run_timeline.cmake (modelled on tests/cli/compose_progress.cmake, inputs -DWS= -DROOT= -DWORK=): an offline `midigenesis_ws compose --json` (all windows accepted) has no `run_timeline` key and its text output has no "timeline:" line; register it in tests/cli/CMakeLists.txt beside cli.compose_locked as `backlog.mg_3034.ac01_all_accepted_output_unchanged` with TIMEOUT 900; the existing cli.compose_* tests must still pass unchanged

- [ ] T013 Mode `order` (FR-002, SC-004): a compose with one worker whose every answer is rejected; the timeline has the order in which the parts were checked; and the time-limit case of tests/cli/compose_progress.cmake lists the parts left

## Phase 6: Polish

- [ ] T011 Regenerate and check the interface index for the new schema literal "mg.run_timeline/1" (MODE=write then MODE=check, "0 defects"); honesty-reasons entry for the new driver program; core-step-dropped rows if needed
- [ ] T012 Re-configure, build `mg_core_tests` and `midigenesis_ws` through the build token; run `ctest -R "^backlog\.mg_3034\.|^cli\.compose_"`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012.

## Parallel opportunities

T004 (test file) beside T003 (source).

## Implementation strategy

MVP: US1 and US2 together (one acceptance sentence), the CLI surface, then the planted oracle.
