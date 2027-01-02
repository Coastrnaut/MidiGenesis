# Tasks: Attempted, accepted or never attempted, per window, with its response (MG-3020)

**Input**: specs/3020-mg-3020-cap-workspace-locks-window-status-eng/ (spec, plan, research, data-model, contracts/window-state.md, quickstart)

**Tests**: required (SC-001..SC-006). Feature test regex: `^backlog\.mg_3020\.` (also rerun `^core\.fullsong_records$`)

## Phase 1: Setup

- [x] T001 Read src/orchestration/fullsong_records.cpp (windowClass, windowOutcomesJson, the summary builder near line 700), include/midigenesis/orchestration/full_song_workflow.h (WindowReport, WindowAttempt, TimeStop) and tests/tools/real_validation.cpp near line 5418 (the only production caller)

## Phase 2: Foundational

- [x] T002 In include/midigenesis/orchestration/fullsong_records.h declare per contracts/window-state.md: `WindowAttemptState { Accepted, Attempted, NeverAttempted, Unknown }`, `windowAttemptStateName` ("accepted | attempted | never_attempted | unknown"), `WindowState {state, notSentReason}`, `windowAttemptState(const WindowReport&, const std::vector<RequestRecord>& = {}, const TimeStop* = nullptr)`, and change `windowOutcomesJson(windows, const std::vector<RequestRecord>& requests = {}, const TimeStop* timeStop = nullptr)`
- [x] T003 Implement `windowAttemptState` in src/orchestration/fullsong_records.cpp: Accepted when `windowAccepted(w)`; offline windows are Accepted, Attempted, or NeverAttempted when their turn never came (T015); Attempted as soon as one request was sent (a request record of the window, or an attempt with an answer, a tool call or a failure on the wire, or `real.uncertain`), whatever refused a later one; else NeverAttempted with the first reason that fits: `time_stop` (key in `timeStop->remaining`, or `orch.parallel.budget_time`), `budget` (BudgetExhausted), `cancel` (Cancelled, but not the song's stop), `halt` (codes `real.*` and `budget.*`, the song's stop, or no code because its turn never came), `before_sending`

## Phase 3: User Story 1 - which windows were tried and what came back (P1)

**Independent test**: `backlog.mg_3020.ac01_window_states_with_response`, `backlog.mg_3020.ac02_planted_state_rejected`.

- [x] T004 [US1] In `windowOutcomesJson` add `attempt_state` to every entry, `not_sent_reason` to never-attempted entries and `source_response` to the others: provider windows that are accepted or attempted take the last `RequestRecord` with `window == key` in send order -> {"source": "provider", "recorded": true, request_id, text_sha256, stop_reason, failure_code}; none found -> {"source": "provider", "recorded": false}; offline windows -> {"source": "offline_engine"}; never-attempted windows have none. Every existing field unchanged
- [x] T005 [US1] In tests/tools/real_validation.cpp (~line 5418) pass the run's request records and the report's time stop to `windowOutcomesJson`
- [x] T006 [P] [US1] Create tests/core_standalone/window_state_check.cpp mode `states`: four planted WindowReports (accepted after one repair; attempted twice and refused; provider failure after sending; never sent, BudgetExhausted) plus a fifth in a planted TimeStop (time_stop), an uncertain one (attempted) and an offline one; planted RequestRecords; assert each state, reason and response (accepted names its last request); print `window_state_check: OK states`
- [x] T007 [US1] Mode `planted`: an oracle `statesHold(outcomes, truth)`; planted outcomes where the unsent window reads attempted, and where the accepted window has no source_response, are rejected; the real outcomes are accepted; print `window_state_check: OK planted`

## Phase 4: User Story 2 - count them across a batch (P2)

**Independent test**: `backlog.mg_3020.ac03_summary_counts`.

- [x] T008 [US2] In the summary builder of src/orchestration/fullsong_records.cpp add per row `attempt_states` {accepted, attempted, never_attempted} when every outcome has `attempt_state`, else the string "not_recorded"; `windows.complete/missing` unchanged
- [x] T009 [US2] Mode `summary` in tests/core_standalone/window_state_check.cpp: two planted cell folders (one new-format, one old-format without attempt_state); counts sum to the window count for the new one; the old one keeps complete/missing and shows "not_recorded"; print `window_state_check: OK summary`
- [x] T010 [US2] Register in tests/workspace/CMakeLists.txt: `mg_test_program(mg_core_tests window_state_check core_standalone/window_state_check.cpp)` with mg_core and `mg_apply_flags`, and three tests `backlog.mg_3020.ac01_window_states_with_response` (states), `backlog.mg_3020.ac02_planted_state_rejected` (planted), `backlog.mg_3020.ac03_summary_counts` (summary), each with PASS_REGULAR_EXPRESSION `window_state_check: OK <mode>`

- [x] T013 Research's case (FR-002, SC-004): a sent request whose repair the budget refused is attempted with its response, with and without the request log; the stop codes of a real run; an error run without windows is not recorded (FR-005); in the modes `states` and `summary`

- [x] T014 In src/orchestration/full_song_workflow.cpp a window knows from the start whether the AI service or the offline engine writes it, and that it was not asked for until its turn comes (FR-002); mode `workflow`, a compose whose first request is declined

- [x] T015 An engine window whose turn never came is never attempted (FR-002); `nothingPlanned`; `windowStateLines(report)` in src/orchestration/song_outcome.cpp with the words that a missing part already has (FR-008); mode `shown` (SC-005)
- [x] T016 `midigenesis_ws compose` (src/cli_ws/ws_cli.cpp, after group 3, together with phase 7 of MG-3028): `windows` in the JSON answer from `windowOutcomesJson`, `windowStateLines` in the text, without listing the parts of a time stop twice (FR-007, FR-008)
- [x] T017 The song tool (src/mcp/tools/song_workspace_tools.cpp, after feat/chart4): the same list, and the optional `time_limit_seconds` (FR-007)
- [x] T018 User-path test `cli.compose_stop_limit` in tests/cli/compose/test_compose_stop_path.cpp and `backlog.mg_3028.tool_limit` in tests/core_standalone/compose_stop_tool_check.cpp, through the real command and the song tool on a compose that its time limit stops, reading the shown text (SC-006); it must fail on the code before T015. The planted fault, an unsent window shown as attempted, is a patch that is not run (Decision 494, 2026-12-31: "must fail on the code before T015" concerns records only, not a risk area; the ordinary tests are enough.)

## Phase 5: Polish

- [x] T011 Add the three tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them; add an honesty entry for the new driver in tests/r6/end_user_paths/honesty-reasons.json (PASS_REGULAR_EXPRESSION with a new program)
- [x] T012 Build `mg_core_tests` (and `real_validation`) through the build token; run `ctest -R "^backlog\.mg_3020\.|^core\.fullsong_records$"` and `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005; T006/T007 after T004; T013 and T014 after T007; T008 -> T009 -> T010 -> T011 -> T012; T018 (red) -> T015 -> T016, T017.

## Parallel opportunities

T006 (test file) beside T004/T005.

## Implementation strategy

MVP: US1. Then the summary (US2), then the answers of the command and the tool: without them no person sees a state, and the feature is not recorded.

## Phase 6: After the outside reading of 2026-12-31

- [x] T019 A sent request never reads as not sent (FR-001, FR-002, FR-006, SC-007): `requestsSent` counted in src/orchestration/full_song_workflow.cpp, the state `unknown` and the class `stopped_after_sending` in src/orchestration/fullsong_records.cpp, the text in src/orchestration/song_outcome.cpp; tests first in tests/core_standalone/window_state_check.cpp (`states`, mode `counted`) and tests/core_standalone/fullsong_records_check.cpp
- [x] T020 A request counts as sent once Claude Code has run (FR-002, FR-009, SC-008): `requestLeft` in include/midigenesis/ai/provider.h, read by `failedBeforeSending` (src/ai/keys/budget.cpp), set in src/qt/claude_cli_provider.cpp and tests/tools/cli_bridge/cli_tool_loop.cpp; `request_left` in the lines of the checkpoint and `cliEndedAfterStart` for older lines in tests/tools/real_validation.cpp; the mark kept by `offlineStopped`, `withdrawalStopped` and src/ai/factory/factory_run.cpp; every start and every code in contracts/claude-code-endings.md; tests first in tests/qt/test_claude_cli_provider.cpp, tests/qt/test_claude_cli_studio_route.cpp, tests/qt/test_cli_tool_loop.cpp, tests/qt/test_real_validation_cli.cpp and tests/unit/test_budget.cpp
