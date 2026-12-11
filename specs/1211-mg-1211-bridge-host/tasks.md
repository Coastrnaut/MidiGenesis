# Tasks: Tool bridge host (MG-1211)

**Input**: specs/1211-mg-1211-bridge-host/ (spec, plan, research, contracts/host.md); pipe protocol from MG-1210
**Tests**: requested; before the host code.

## Phase 1: Setup

- [ ] T001 Add tools/cli_bridge/bridge_host.h/.cpp to `mg_cli_bridge` and `test_cli_bridge_host` to the link loop in tests/qt/cli_bridge.cmake

## Phase 2: User Story 1 - same as in process (P1)

- [ ] T002 [US1] Test cases `sameResultsAndEventsAsToolLoop` (scripted provider with two tool_use turns through runToolLoop vs the same calls through BridgeHost: equal tool_result text/is_error and equal event tool/executed/isError/note) and `lockedTrackRefusedLikeInProcess` (real MG-611 song tools of a RoleToolSession over a snapshot whose BASS track is locked; song_propose_change refused identically) in tests/qt/test_cli_bridge_host.cpp
- [ ] T003 [US1] BridgeHost: `list`, `call` with schema check, handler, clipping (maxResultChars) or byte bound (resultBoundBytes, `gen.result_too_large`), event log, toolsCalled, in tests/tools/cli_bridge/bridge_host.h/.cpp

## Phase 3: User Story 2 - invalid inputs and limits (P1)

- [ ] T004 [US2] Test cases `invalidInputCountedAndStops` (same error text as the loop; stop `tool.invalid_input` after maxInvalidInputs + 1), `callCapStops` (cap = clamp(maxIterations,1,32) × maxToolCallsPerTurn, `tool.too_many_calls`), `resultBoundMatches` in tests/qt/test_cli_bridge_host.cpp
- [ ] T005 [US2] Invalid-input counting, the call cap and the stop state (`bridge.stopped` for later calls) in tests/tools/cli_bridge/bridge_host.cpp

## Phase 4: User Story 3 - unknown tools and journal (P2)

- [ ] T006 [US3] Test cases `refusalNoticeStopsUnknown`, `journalHooksInOrder` (savedToolResult reused "ok (saved)", beforeTool/afterTool order, a beforeTool refusal stops with its failure), `malformedMessageIsProtocolError` in tests/qt/test_cli_bridge_host.cpp
- [ ] T007 [US3] Refusal notice handling, journal hooks and `bridge.protocol` answers in tests/tools/cli_bridge/bridge_host.cpp

## Phase 5: Transport

- [ ] T008 BridgeHostServer (QLocalServer on `mgcell-<uuid>`, one connection, `poll(ms)` reads lines, answers through BridgeHost, extra connections closed) and test case `bridgeProcessThroughHostServer` (cli_bridge_server child talks to BridgeHostServer; list and a call match in-process) in tests/tools/cli_bridge/bridge_host.cpp and tests/qt/test_cli_bridge_host.cpp

## Phase 6: Polish

- [ ] T009 Build Release (build token), run `test_cli_bridge_host`, `test_cli_bridge_server`, `^(governance|docs)\.` (test token); results into quickstart.md

## Dependencies

T001 → all; US1 → US2 → US3 → T008 (same files). MG-1212 uses BridgeHostServer.
