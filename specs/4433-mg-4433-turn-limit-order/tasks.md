# Tasks: The tool loop's turn limit holds in every order of arrival (MG-4433)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/order-rule.md, quickstart.md in this folder
**Tests**: requested (lead, 2026-12-23: "a test that forces the bad order ... one planted fault").
**Boxes**: every box stays open; they are ticked only from a build and a log (lead's rule). No build in the first step: the
syntax of each changed file is checked with cl /Zs; the build, the test run and the planted fault are tasks of their own,
after the lead's word.
**Branch**: feat/mg-4369-no-silent-repeat (on top of MG-4369, in C:/GIT/MidiGenesis/.claude/worktrees/agent-guard).
Logs: C:/GIT/MidiGenesis-tmp/mg4119-logs/.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Name the red run that this feature answers in tasks.md and research.md R1: C:/GIT/MidiGenesis-tmp/mg4119-logs/mg4369-tests-3.log (turnBudgetHoldsWithoutMaxTurns, 2 tool calls with a budget of 1, under load; 3 of 3 green alone)

## Phase 2: Foundational (the hold in the host server)

- [ ] T002 tests/tools/cli_bridge/bridge_host.h: `BridgeHostServer::setHold(std::function<bool(const Json&)>)` (asked for every complete, parsed line before it is answered; true holds it) and `int callsHeld() const` (lines held at least once); `#include <functional>`; no Qt include in the header
- [ ] T003 tests/tools/cli_bridge/bridge_host.cpp `BridgeHostServer::poll`: a line the hold question holds stays first in the buffer, unanswered, and the loop over lines stops there; the next poll asks again; a held line is counted once in callsHeld; a line that does not parse or is too long is never held (answered with its protocol error as before); when the socket closes, the held line is dropped unanswered

## Phase 3: User Story 1, no tool runs past the turn limit (P1)

**Goal**: with the runner keeping the limit itself, the n-th bridge call is answered only after the stream has shown n tool uses within the budget (contracts/order-rule.md rules 1 to 5).
**Independent test**: turnLimitHoldsWhenTheCallComesFirst in tests/qt/test_cli_tool_loop.cpp.

### Tests (written before the code)

- [ ] T004 [P] [US1] tests/tools/cli_bridge/bridge_fake_cli.cpp: `MG_FAKE_CLAUDE_CALL_FIRST=<ms>` ("a positive whole number"; unset, empty or not positive: as before). McpClient gets `send` (writes the request, returns its id) and `await(id, ms)` (reads until that id or the time is up); `request` becomes send plus await(150000). During the scripted turns the assistant and user lines are kept in a pending list instead of written; before each tools/call: send, await(<ms>), then write the pending lines, then await(150000) if no answer came yet. Lines after the last turn (error_max_turns, the final answer, the result) first write anything still pending. The file's header comment names the setting.
- [ ] T005 [P] [US1] tests/fixtures/mg1212/README.md: a paragraph on MG_FAKE_CLAUDE_CALL_FIRST (what it does, that the test uses 3000, that it works with every script of the folder)
- [ ] T006 [US1] tests/qt/test_cli_tool_loop.cpp turnLimitHoldsWhenTheCallComesFirst: for budgets 1 and 3 with long.json, `ro.listsMaxTurns = false` and `ro.extraEnv["MG_FAKE_CLAUDE_CALL_FIRST"] = "3000"`: sameLoopFields with viaApi, failure tool.loop_limit, stop limit_reached, max_turns_control enforced_by_parent, the run ended by the caller, `record["calls_held"]` above 0; then three_turn.json with the default budget (its turn 2 has two calls, served one by one): ok, not ended by the caller, sameLoopFields with viaApi, calls_held above 0; then unknown_tool.json with the setting: failure tool.unknown like the API loop, 0 tools run, calls_held above 0 (the refusal waits for its line too). No RUN_SERIAL, no repeat, no change to the test's CTest properties.

### Implementation

- [ ] T007 [US1] tests/tools/cli_bridge/cli_tool_loop.cpp TurnLimit: `int shown() const`, the number of distinct tool use ids on assistant lines read within the budget; a line that starts a turn after the budget's last one returns true before anything on it is counted
- [ ] T008 [US1] tests/tools/cli_bridge/cli_tool_loop.cpp runCliToolLoop: when `!ro.listsMaxTurns`, `server.setHold` holds a message whose op is "call" or "refused" while the calls already let through are not fewer than `limit.shown()`, and counts it as let through otherwise; op "list" and anything else is never held. The comment names MG-4433 and the order rule.
- [ ] T009 [US1] tests/tools/cli_bridge/cli_tool_loop.cpp: `rec["calls_held"] = server.callsHeld()` in the loop record ("integer >= 0 ... always 0 when Claude Code keeps the limit itself"), and the MG-4116 comment in ProcessCliInvoker::run (reading the output before the bridge is served) corrected: that reading orders nothing by itself; the hold does
- [ ] T019 [US1] tests/tools/cli_bridge/cli_tool_loop.cpp ProcessCliInvoker::run: the pumps after the process has ended are skipped after a wall-clock kill too (`!out.endedByCaller && !out.timedOut`), because the last drain can raise the count of shown tool uses and a held call must never be served once the runner has ended the program (FR-004; analysis C1)
- [ ] T010 [US1] specs/1212-mg-1212-cli-tool-loop-runner/contracts/cli-loop-record.md is not changed (a passed feature's folder); the new field is documented in contracts/order-rule.md of this folder only

## Phase 4: User Story 2, unchanged when nothing arrives early (P2)

**Goal**: the usual order and the max-turns path behave as before.
**Independent test**: every other row of test_cli_tool_loop.

- [ ] T011 [US2] tests/qt/test_cli_tool_loop.cpp turnBudgetHoldsWithoutMaxTurns: on the max-turns run at its end (`runnerOptions("three_turn.json")`, max_turns_control passed), `record["calls_held"]` is 0; nothing else in the row changes

## Phase 5: Checks, build and planted fault

- [ ] T012 cl /Zs on bridge_host.cpp, cli_tool_loop.cpp, bridge_fake_cli.cpp and test_cli_tool_loop.cpp with the flags from compile_commands.json (scratch zs.cmd); log C:/GIT/MidiGenesis-tmp/mg4119-logs/mg4433-zs-1.log
- [ ] T013 After the lead's word: build mg_qt_tests through the build token (`-DMAX_WAIT=3000` before `-P`), then `ninja -n mg_qt_tests` says no work to do, in the log; log mg4433-build-1.log
- [ ] T014 After T013: `ctest -R "^test_cli_tool_loop$"` through the test token (`-DPOOL=test` before `-P`), green, with the new row's time; log mg4433-tests-1.log
- [ ] T015 The planted fault as a patch C:/GIT/MidiGenesis-tmp/mg4119-logs/mg4433-plants/p1-hold-lets-everything-through.patch (the hold question in runCliToolLoop always answers false); it applies with `git apply --check` on the branch tip
- [ ] T016 After T013: the planted fault built and run (plant.sh), turnLimitHoldsWhenTheCallComesFirst red because 2 tool calls run with a budget of 1 against the API loop's 1, then reverted and rebuilt; log mg4433-plant-p1.log

## Phase 6: Polish

- [ ] T017 [P] Public page: none of docs/ names how the runner keeps the turn limit (checked with `git grep -n "max-turns\|enforced_by_parent" <tip> -- docs/cli docs/guide`); the result is written in the spec's Assumptions
- [ ] T018 Report the tip, the regex `^test_cli_tool_loop$` and the plant patch to the lead

## Dependencies

- T002 then T003 (the server's hold) before T008.
- T004 and T005 are independent of the server (different files) and can be written first.
- T006 needs T004 (the setting) and T009 (the field); it is written before T007 to T009 and is red on today's code until they land.
- T007 before T008; T008 and T009 in the same file, in order.
- T019 in the same file, after T009.
- T011 after T009.
- T012 after every code task; T013 to T016 only after the lead's word; T016 after T015.

## Parallel example

- T004 (bridge_fake_cli.cpp) and T005 (README) and T002/T003 (bridge_host) touch different files.

## Implementation strategy

MVP is User Story 1 (T002 to T009): it closes the race. User Story 2 adds one assertion. Everything is one commit group on
the branch, one commit per step.

## Phase 7: Convergence

- [ ] T020 After T013: run every test that uses the changed host server and runner, not only test_cli_tool_loop: `ctest -R "^(test_cli_tool_loop|test_cli_bridge_host|test_cli_bridge_server|test_cli_tool_census|test_real_validation_cli)$"` through the test token (`-DPOOL=test` before `-P`), all green; log mg4433-tests-1.log (replaces T014's regex) per SC-003, US2/AC1 (partial)

## Phase 8: Amendment 001 (reader SS faults)

- [ ] T021 Tests for both faults in tests/qt/test_cli_tool_loop.cpp (stand-in keys `bridge` false and `exit_after_call` in tests/tools/cli_bridge/bridge_fake_cli.cpp). No red run on the code before the repair (lead 2026-12-23, as for MG-4379): it is replaced by the two caught plants of T024, which take the repair out again; each test counts once its plant has made it red
- [ ] T022 Repair in tests/tools/cli_bridge/cli_tool_loop.cpp: no bridge service once the program has ended (parent-enforced limit); TurnLimit::claim matches a call to an unclaimed bridge tool use of the same name without a result
- [ ] T023 The five test targets green after the repair; log mg4433-ss-green.log
- [ ] T024 One planted fault per repair, kept as a patch outside the repository, each taking its repair out again (mg4433-plants/ss1-serve-after-the-program-ended.patch, ss2-any-tool-use-lets-a-call-through.patch); each makes its test red in the warm integ/gate-2 tree (this replaces T021's red run); logs mg4433-ss-plant-1.log and mg4433-ss-plant-2.log

## Phase 9: Convergence

- [ ] T025 Test in tests/qt/test_cli_tool_loop.cpp: with the runner keeping the limit (`ro.listsMaxTurns = false`) and `MG_FAKE_CLAUDE_CALL_FIRST` longer than a short wall-clock limit, a held call never runs (`toolCallsExecuted == 0`) and the record says `stop` `timeout` with `cli.timeout` (tests/tools/cli_bridge/cli_tool_loop.cpp:285, :420-422), per FR-004 (partial)
