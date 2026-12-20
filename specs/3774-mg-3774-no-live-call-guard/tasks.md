# Tasks: No live model call outside a consented run (MG-3774)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/live-call-guard.md, quickstart.md
**Tests**: required by the acceptance criteria (AC-1..AC-4); planted stand-ins only, never a live call.

## Phase 1: Setup

- [X] T001 Confirm the slot branch `feat/mg-3774-no-live-call` builds (`mg_core_tests`, `mg_qt_tests`, `mg_repo_check`) through the build token

## Phase 2: Foundational (the Qt-free rule)

- [X] T002 Create include/midigenesis/ai/live_call_guard.h: `kNoLiveCallsVariable` ("MG_NO_LIVE_CALLS", on only at exactly "1"), `kPlantedStandInPortsVariable` ("MG_PLANTED_STAND_IN_PORTS", comma-separated decimal ports 1..65535, invalid items ignored), `kLiveRefusedCode` ("provider.live_refused"), `LiveRoute` {claude_cli, claude_api, compatible_https, local_http}, `noLiveCalls()`, `plantedStandInPorts()`, `registerPlantedStandInPort(int)` (appends without duplicates), `isLoopbackHost()`, `isPlantedHttpTarget()`, `classifyHttpRoute()`, `plantedStandInMarker()` (built from two pieces), `bytesCarryPlantedMarker()`, `liveCallRefusal(route, target, planted)` (returns the Error and writes one stderr line `provider.live_refused route=<route> target=<target>: <reason>`), `checkUsageReportArgs()` (`-p` once, next item exactly `/usage`, else `cli.usage.bad_argument`)
- [X] T003 Implement src/ai/live_call_guard.cpp (Qt-free, platform::getEnv / setEnv)
- [X] T004 [P] Core tests tests/core/ai/live_call_guard_check.cpp registered as `core.live_call_guard` in tests/core/CMakeLists.txt (switch values, ports parsing and registration, loopback hosts, route classes, marker match, usage args incl. planted path-shaped prompt `C:/Program Files/Git/usage`)

## Phase 3: User Story 1 - live routes refuse (P1)

**Independent test**: with the switch on, each route refuses with `provider.live_refused`, 0 processes, 0 network objects; mocks still work.

- [X] T005 [US1] src/qt/llm.cpp `guardedPostJson`: refusal after `evaluateEndpoint`, before the system-resolver lookup (or, with an injected resolver, after the resolved-address checks) and before `countNetworkObject`
- [X] T006 [US1] src/qt/claude_cli.cpp + include/midigenesis/qt/claude_cli.h: `cliProgramIsPlantedStandIn(program)` (marker scan cached by path, size, time); `runClaudeCli` refuses after the program-file read and before the auth preflight
- [X] T007 [US1] src/qt/cli_studio_route.cpp: `findProgram` refuses the `--version` probe for a non-stand-in under the switch; `readUsage` refuses before the start (usage-log entry with `provider.live_refused`)
- [X] T008 [US1] tests/tools/cli_bridge/cli_tool_loop.cpp: the tool-bridge client's own start refuses under the switch
- [X] T009 [US1] tests/support/mg_test_runner_main.cpp: the planted marker in all three runners (`<runner> --planted-marker` prints it)
- [X] T010 [US1] tests/support/mock_http_server.h: register the listening port as a planted stand-in
- [X] T011 [US1] Route tests tests/qt/test_live_call_guard.cpp (`qt.live_call_guard`): CLI with a non-marker program file, usage reader, version probe, Claude API, compatible HTTPS, unregistered loopback, factory-built providers; mock server and fake CLI still work; refusal line on stderr

## Phase 4: User Story 2 - every test runs under the guard (P1)

**Independent test**: governance.no_live_calls_env passes on the suite and fails on a planted unguarded test.

- [X] T012 [US2] CMakeLists.txt: deferred step walking all directories, appending `MG_NO_LIVE_CALLS=1` to ENVIRONMENT of every test (CMake 3.28 DIRECTORY form)
- [X] T013 [US2] tools/repo_check/checks/no_live_calls.cpp: `mg_repo_check no-live-calls --ctest-json FILE` with self-test
- [X] T014 [US2] tests/governance/no_live_calls/no_live_calls.cmake + registration of `governance.no_live_calls_env` (listing, check, planted unguarded test)
- [X] T015 [US2] Fix tests that reach unregistered loopback ports under the switch (register the port or expect `provider.live_refused`), found by running the provider, CLI, factory, keys and spend-safety suites

## Phase 5: User Story 3 - usage reader argument rule (P1)

- [X] T016 [US3] src/qt/cli_studio_route.cpp `readUsage`: `checkUsageReportArgs` on the full argument list before any start; refusal recorded in the usage log
- [X] T017 [US3] Route test in tests/qt/test_live_call_guard.cpp: prefix args planting a second `-p` with a path-shaped prompt -> `cli.usage.bad_argument`, fake not started (planted counter file unchanged)

## Phase 6: User Story 4 - consented runs unchanged (P2)

- [X] T018 [US4] Test in tests/qt/test_live_call_guard.cpp: the same mock send sequence through the fake CLI and the mock server with the switch unset and set; unset: identical send count and records; set with a non-marker program: refused before any send

## Phase 7: Polish

- [X] T019 Regenerate the interface index if a new interface literal appears; run governance.interface_index and governance.r6_test_honesty (add honesty reasons for new pass-pattern tests)
- [ ] T020 `git merge main`, targeted tests (feature, factory, cli_usage_reader, provider, keys, spend-safety, governance), `ctest --preset agent-ninja-product`

## Dependencies

T002-T003 before all; T009-T010 before T012 (suite must pass with the switch); T012 before T014-T015; T016 needs T002.
Parallel: T004 with T005-T008; T013 with T011.

## Implementation strategy

MVP = Phase 2 + US1 + US2 (guard on and enforced in CTest); then US3, US4, polish.

## Phase 8: Convergence

- [X] T021 Add a factory-built live provider case (ProviderFactory chain, local endpoint on an unregistered loopback port, network mode LocalOnly) that fails with `provider.live_refused` and creates no network object, in tests/qt/test_provider_factory.cpp per FR-012 (partial)
- [X] T022 Assert the one-line stderr refusal (`provider.live_refused route=<route> target=<target>`) and that it holds no prompt text, in tests/qt/test_claude_cli_live_guard.cpp per FR-004 (partial)
