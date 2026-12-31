# Tasks: A role's tool loop keeps its time budget

**Input**: specs/4649-mg-4649-role-loop-time-and-store/ (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)
**Tests**: requested, red first. Each test task comes before its code task and names its CTest name. Logs go to
C:/GIT/MidiGenesis-tmp/spec-handover/mg-4649/ ($H below). Plants are patches in $H/plants/, written and never run without the
owner's yes. A task box is ticked only from its log, naming the log and the sha (tick rule).
**Builds**: only by C:/GIT/MidiGenesis-tmp/BUILD-ORDER.md, named targets (mg_core_tests, mg_studio_tests), through the build token.

## Phase 1: Setup

- [x] T001 Write $H/base.txt with the branch, its base sha (main 6ce317f03b) and the worktree used for the build (BUILD-ORDER.md)

## Phase 2: Foundational

- [x] T002 Add `std::int64_t maxLoopMillis = 0;` to ProviderBudget in include/midigenesis/orchestration/role.h, with its comment
  "0 = maxMillis x turns of the loop (saturating); with maxMillis <= 0 too, no time check; negative counts as 0", and
  `std::function<std::int64_t()> roleClockMs;` to SessionConfig in include/midigenesis/orchestration/coordinator.h ("empty in the
  product; a test clock for the roles' budgets")

## Phase 3: User Story 1 - A loop whose time is spent sends nothing more (P1) MVP

**Goal**: no send at or over the loop's time budget; the late single answer is kept. **Independent test**: the core cases below.

- [x] T003 [US1] Write the red core test tests/r6/provider_cancel/role_loop_time_check.cpp (harness of
  role_late_answer_kept_check.cpp: scripted provider with tool turns, a clock advanced per send, `role_loop_time_check <case>`,
  OK line "role_loop_time_check: OK (<case>)") with cases: over_budget_refused (turn 3 not sent, provider count unchanged, failure
  budget.time, limitText set, fallbackCode "budget"), at_budget_refused, under_budget_sent, late_single_answer_kept (one answer over
  maxMillis, loop total under budget: sent on, lateMillis kept), default_budget (maxLoopMillis 0 = maxMillis x turns),
  no_time_set (maxMillis 0 and maxLoopMillis 0: no refusal), staged_kept (proposals staged in turns 1-2 present after the refusal),
  words (message "the role's time for this run is used up (" ... "since its first request, limit" ... "); nothing more was sent");
  register them in tests/r6 CMake as backlog.mg_4649.core_<case>; log the red run to $H/red-core.log
- [x] T004 [US1] Implement in src/orchestration/roles/role.cpp: LoopBudgetGuard takes the loop's budget (maxLoopMillis, else
  maxMillis x turns saturating, none when both <= 0), notes the clock at the start of its first send, and before every later send
  refuses with LimitExceeded "budget.time" when max(0, now - first) >= budget, after the calls and tokens checks; durations worded
  "N min M s"; log the green run to $H/green-core.log
- [x] T005 [P] [US1] Write plants $H/plants/p01-no-check.patch (FR-002: the time check removed), $H/plants/p02-one-request.patch
  (FR-004: compared with maxMillis of one request instead of the loop budget), $H/plants/p03-over-only.patch (FR-002: ">" instead of
  ">="), $H/plants/p04-default.patch (FR-001: default = maxMillis, not times turns), $H/plants/p05-staged-dropped.patch (FR-003:
  proposals cleared on budget.time), each naming the case it must turn red

## Phase 4: User Story 2 - Time counts only for requests of this run (P1)

**Goal**: the start is the first send of this run; replayed turns count no time. **Independent test**: the core cases below.

- [x] T006 [US2] Add red core cases to tests/r6/provider_cancel/role_loop_time_check.cpp: replayed_no_time (a durable loop with two
  recorded turns an hour earlier on the test clock; the resumed loop sends its next turn and its time counts from that send),
  replay_only_never_refused, clock_back (the clock goes back by 1e19 ms, more than 64 bits hold: sent), saturating (maxMillis near INT64_MAX x turns: no
  overflow, sent); registered as backlog.mg_4649.core_<case>; red log $H/red-core-us2.log
- [x] T007 [US2] Make them green in src/orchestration/roles/role.cpp (start set only by a send that reaches the inner provider;
  clip at 0; saturating product); log $H/green-core-us2.log
- [x] T008 [P] [US2] Plants $H/plants/p06-start-at-guard.patch (FR-005: start at the guard's construction, not the first send),
  $H/plants/p07-negative.patch (FR-008: no clip at 0)

## Phase 5: User Story 3 - No more paid turns without the person (P2)

**Goal**: a resumed run stops at the role for time, says so, sends nothing on reopen, and Resume gives a new budget.
**Independent test**: the window cases below, offscreen.

- [x] T009 [US3] Write the red window test tests/gui/test_mg4649_loop_time.cpp (harness of tests/gui/test_mg4765_resume_model.cpp:
  Song, run, pressResume, interrupted; a role clock set through ComposerSessionService::setRoleClock that jumps past the loop's
  budget after the first send of the resumed run) with slots: resumedStopsByTime (status "Stopped at <role>: its time for this run
  ran out. Nothing more was sent and the run is kept." plus " Resume interrupted run sends paid requests again, with new time." for
  a paid address; coordinator status Cancelled), reopenSendsNothing (close and reopen: MOCK count unchanged), resumeGivesNewTime
  (one Resume sends again), freeModelWords (loopback model: " Choose Resume interrupted run to go on, with new time.");
  registered in tests/qt/CMakeLists.txt as backlog.mg_4649.window_<slot> with RESOURCE_LOCK qt-offscreen and the offscreen
  ENVIRONMENT; the clock seam goes in with it so the test compiles (SessionConfig::roleClockMs copied into each role's
  ProviderBudget::nowMs in src/orchestration/coordinator.cpp; ComposerSessionService::setRoleClock in src/gui/composer_session.h/.cpp;
  no behaviour: empty in the product); red log $H/red-window.log
- [x] T010 [US3] Implement the budget.time branch of the stop sentence in src/gui/composer_session.cpp (before the generic limit
  sentence; paid run: Resume sends paid requests again); green log $H/green-window.log
- [x] T011 [P] [US3] Plants $H/plants/p08-resend-on-open.patch (FR-006: the stopped role asked again on reopen without Resume) and
  $H/plants/p09-generic-words.patch (FR-007: budget.time falls to the generic limit sentence)

## Phase 6: Polish and cross-cutting

- [x] T012 Words: add the refusal message and the two stop sentences to C:/GIT/MidiGenesis-tmp/closeout/words-ad7e-g12.md (when
  shown, the words, before: nothing / the generic limit sentence)
- [x] T013 Guard tests stay green: `ctest -R "^(core\.r6_role_late_answer_kept|backlog\.mg_4765\.|backlog\.mg_4735\.)"`
  (MG-832, ruling 412, MG-4735); log $H/guards.log
- [x] T014 (2026-12-30, from the log: gate MG-1807 run 20261230T185651Z at 25f1369be9, C:/GIT/MidiGenesis-tmp/evidence-backup-g29/test-product.log, sha256 53407c28ef, "100% tests passed out of 6134" on the product tier: backlog.mg_4649.* and test_mg4649_loop_time no. 1955 Passed; area: tests/orchestration 66 of 66, tests/qt 2056 of 2058; not run: fullsong.fsc_qualify_local, skipped, and test_workspace_archive_large, label full) Targeted tests after the last merge of main: the feature's cases, the orchestration and qt area tests with the
  NOT-OUTSIDE-THE-GATE pattern and the key-store list excluded (names in the log), `ctest --preset agent-ninja-product` because
  tests/ and CMake changed; logs $H/area.log, $H/product.log
- [x] T017 The part's user path with a kill (cycle-time rule 2(d)): backlog.mg_4649.window_kill_and_restart, a separate studio
  process resumes a run that stops by time and is killed after the stop is stored; a new window on the same song sends
  nothing and starts nothing on opening, the run can still be resumed, and Resume goes on with new time; log in
  C:/GIT/MidiGenesis-tmp/spec-handover/mg-4649/
- [x] T015 Run /speckit-converge through the Skill tool and implement what it appends
- [x] T016 (`closeout/box-verdicts-g14.md`, outside reader at b8af58b861: lists commit e0f9d1cc16 after all MG-4649 code and tests; governance.generated_staleness_labels, interface_index, test_audit_selftest, r6_studio_action_audit and screenshot_inventory green in gate 14, MG-1807 run 20261228T230637Z) Renew the generated lists in a separate last commit

## Dependencies

- T002 before all. US1 (T003-T005) before US2 (T006-T008: same file and guard). US3 (T009-T011) needs T004 (the refusal) and T002.
- T012 any time after T010's words are fixed; T013-T016 last, in order.

## Parallel

- Plant tasks T005, T008, T011 are [P] (files outside the repo). T009 (window test) can be written while T006-T007 are built.

## Implementation strategy

- MVP: US1 (the guard's check) closes the money fault on its own; US2 makes resumed loops right; US3 words the resumed stop.

## For the reader: test expectations changed after a run

- `backlog.mg_4649.window_resumed_stops_by_time` (a3f00a5dfd, 55550556a2): it now expects 4 requests and the stop at "Rhythmic analyst"
  (it expected 3 and any role). A debug run that logged each request (role and turn count) showed why: the music
  theorist's resumed request replays its 2 earlier turns, so its loop reaches its own number of turns with that one request
  and that part is done offline (tool.loop_limit, which does not stop a resumed run). The next role, the rhythm specialist
  (titled Rhythmic analyst), sends its first request, which takes an hour on the test clock, and its next turn is refused
  with budget.time. The run then stops there, as FR-003 requires. The time sentence, the Cancelled state and "the next turn
  was not sent" are unchanged.
- 24a02dac80 changed the test clock from an hour to a day per request on a wrong guess (that the loop's time was over an
  hour); 5dfa777aac reverts it. The clock moves an hour per request, as written first.
- Logs: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/green-run-4650-4649.log and green-run2-4650-4649.log (red, 4 requests),
  C:/GIT/MidiGenesis-tmp/spec-handover/mg-4649/debug-run.log (the request log; the debug line was never committed),
  green-window2.log (the title), C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/green-run3-4650-4649.log (71 of 71).

- T003 and T006 (outside reading of 12-28): seven cases were green before the code, as guards are, because they check that a
  turn that should go is sent: under_budget_sent, late_single_answer_kept and no_time_set (T003), and replayed_no_time,
  replay_only_never_refused, clock_back and saturating (T006). The red run (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/
  red-run-4650-4649.log) shows the other five red: over_budget_refused, at_budget_refused, default_budget, staged_kept, words.
  The cases are registered from tests/r6/provider_cancel (CMake in tests/core), as backlog.mg_4649.core_<case>.
- T006, clock_back (2026-12-31): until then the case went back by 9e18 ms only, which still fits in 64 bits. It showed that a
  request is sent after the clock went back, but not the clip at 0: a plain subtraction passed it too (closeout/
  plant-MG-4649-n094r.log). It now goes back by 1e19 ms in two steps.
- Finding 10 (outside reading of 12-28): the code is 8840978fad (the time stop with no calls left says so and offers no Resume).
  Its test `backlog.mg_4649.window_time_stop_no_calls_left` was written first (6649760172, 4 calls) but went red on its count,
  not its sentence (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/red3-run.log: 3 requests). Probes: with 5 calls the rhythm
  specialist meets its time limit with calls left (red3c-run.log; the Resume sentence is true there); with 3 calls the role's
  own call check, which stands before the time check, stops it first and the run says "this run has no calls left"
  (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4649/probe3-run.log). So the time stop with no calls left is not reached through
  the window, and no red of the new branch is shown. The test (0ec27ce14e) now guards the reachable case with 3 calls: the
  stop never offers Resume with new time. Green log: mg-4650/green4-run.log.

## Phase 7: Convergence

- [x] T018 Add window case backlog.mg_4649.window_first_run_offline_named in tests/gui/test_mg4649_loop_time.cpp (registered in tests/qt/CMakeLists.txt): a first (not resumed) run whose role loop uses up its time finishes, the role is among ComposerSessionService::offlineRoles() with the reason "the role's time for this run is used up (...); nothing more was sent", and the role's next turn is not sent, per FR-003 and FR-007 (partial)
