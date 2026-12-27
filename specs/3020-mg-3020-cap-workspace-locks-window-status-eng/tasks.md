# Tasks: Attempted, accepted or never attempted, per window, with its response (MG-3020)

**Input**: specs/3020-mg-3020-cap-workspace-locks-window-status-eng/ (spec, plan, research, data-model, contracts/window-state.md, quickstart)

**Tests**: required (SC-001..SC-003). Feature test regex: `^backlog\.mg_3020\.` (also rerun `^core\.fullsong_records$`)

## Phase 1: Setup

- [ ] T001 Read src/orchestration/fullsong_records.cpp (windowClass, windowOutcomesJson, the summary builder near line 700), include/midigenesis/orchestration/full_song_workflow.h (WindowReport, WindowAttempt, TimeStop) and tests/tools/real_validation.cpp near line 5418 (the only production caller)

## Phase 2: Foundational

- [ ] T002 In include/midigenesis/orchestration/fullsong_records.h declare per contracts/window-state.md: `WindowAttemptState { Accepted, Attempted, NeverAttempted }`, `windowAttemptStateName` ("accepted | attempted | never_attempted"), `WindowState {state, notSentReason}`, `windowAttemptState(const WindowReport&, const TimeStop* = nullptr)`, and change `windowOutcomesJson(windows, const std::vector<RequestRecord>& requests = {}, const TimeStop* timeStop = nullptr)`
- [ ] T003 Implement `windowAttemptState` in src/orchestration/fullsong_records.cpp: Accepted when `windowAccepted(w)`; Attempted whenever `errorCode == "real.uncertain"` (an earlier process dispatched it, even with no attempt in this record); NeverAttempted when not accepted and no attempt has `!beforeSending` (no attempts included) and the window is a provider window; Attempted otherwise; offline windows are Accepted or Attempted. Reason for NeverAttempted, "the first that fits in that order": `time_stop` (key in `timeStop->remaining`), `budget` (BudgetExhausted), `cancel` (Cancelled), `halt` (last failure code starts with real.halt, real.cap, real.gate or real.deadline), `before_sending`

## Phase 3: User Story 1 - which windows were tried and what came back (P1)

**Independent test**: `backlog.mg_3020.ac01_window_states_with_response`, `backlog.mg_3020.ac02_planted_state_rejected`.

- [ ] T004 [US1] In `windowOutcomesJson` add `attempt_state` to every entry and `not_sent_reason` to never-attempted entries; when `requests` is not empty add `source_response`: provider windows that are accepted or attempted take the last `RequestRecord` with `window == key` in send order -> {"source": "provider", "recorded": true, request_id, text_sha256, stop_reason, failure_code}; none found -> {"source": "provider", "recorded": false}; offline windows -> {"source": "offline_engine"}; never-attempted windows have none. Every existing field unchanged
- [ ] T005 [US1] In tests/tools/real_validation.cpp (~line 5418) pass the run's request records and the report's time stop to `windowOutcomesJson`
- [ ] T006 [P] [US1] Create tests/core_standalone/window_state_check.cpp mode `states`: four planted WindowReports (accepted after one repair; attempted twice and refused; provider failure after sending; never sent, BudgetExhausted) plus a fifth in a planted TimeStop (time_stop), an uncertain one (attempted) and an offline one; planted RequestRecords; assert each state, reason and response (accepted names its last request); print `window_state_check: OK states`
- [ ] T007 [US1] Mode `planted`: an oracle `statesHold(outcomes, truth)`; planted outcomes where the unsent window reads attempted, and where the accepted window has no source_response, are rejected; the real outcomes are accepted; print `window_state_check: OK planted`

## Phase 4: User Story 2 - count them across a batch (P2)

**Independent test**: `backlog.mg_3020.ac03_summary_counts`.

- [ ] T008 [US2] In the summary builder of src/orchestration/fullsong_records.cpp add per row `attempt_states` {accepted, attempted, never_attempted} when every outcome has `attempt_state`, else the string "not_recorded"; `windows.complete/missing` unchanged
- [ ] T009 [US2] Mode `summary` in tests/core_standalone/window_state_check.cpp: two planted cell folders (one new-format, one old-format without attempt_state); counts sum to the window count for the new one; the old one keeps complete/missing and shows "not_recorded"; print `window_state_check: OK summary`
- [ ] T010 [US2] Register in tests/workspace/CMakeLists.txt: `mg_test_program(mg_core_tests window_state_check core_standalone/window_state_check.cpp)` with mg_core and `mg_apply_flags`, and three tests `backlog.mg_3020.ac01_window_states_with_response` (states), `backlog.mg_3020.ac02_planted_state_rejected` (planted), `backlog.mg_3020.ac03_summary_counts` (summary), each with PASS_REGULAR_EXPRESSION `window_state_check: OK <mode>`

## Phase 5: Polish

- [ ] T011 Add the three tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them; add an honesty entry for the new driver in tests/r6/end_user_paths/honesty-reasons.json (PASS_REGULAR_EXPRESSION with a new program)
- [ ] T012 Build `mg_core_tests` (and `real_validation`) through the build token; run `ctest -R "^backlog\.mg_3020\.|^core\.fullsong_records$"` and `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005; T006/T007 after T004; T008 -> T009 -> T010 -> T011 -> T012.

## Parallel opportunities

T006 (test file) beside T004/T005.

## Implementation strategy

MVP: US1. Then the summary (US2) and polish.
