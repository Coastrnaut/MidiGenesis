# Tasks: Tool bridge MCP server (MG-1210)

**Input**: specs/1210-mg-1210-bridge-mcp-server/ (spec, plan, contracts/pipe-protocol.md, contracts/mcp-subset.md)
**Tests**: requested by the spec's acceptance scenarios; written before the code.

## Phase 1: Setup

- [X] T001 Create tests/qt/cli_bridge.cmake (library `mg_cli_bridge` from tests/tools/cli_bridge/*.cpp except the program mains, linking mg_core Qt6::Core Qt6::Network; program `cli_bridge_server` in mg_qt_tests; links for the test programs) and include it once from tests/qt/CMakeLists.txt after the mg_real_validation block

## Phase 2: Foundational

- [X] T002 Write tests/tools/cli_bridge/bridge_protocol.h: pipe ops `list`, `call`, `refused`; `kBridgeLineBound = 1 MiB`; `kBridgeCallWaitMs = 120000`; the call id format `mcp-<n>`; the accepted MCP protocol versions (2025-06-18, 2025-03-26, 2024-11-05)

## Phase 3: User Story 1 - exactly the cell's tools (P1)

- [X] T003 [US1] Test cases `listsExactlyTheParentTools` (byte-identical canonical dumps, parent order, no extras) and `initializeNamesMgcell` in tests/qt/test_cli_bridge_server.cpp over an in-memory fake link
- [X] T004 [US1] McpBridgeServer: initialize, notifications ignored, ping, tools/list from the list fetched once from the link, in tests/tools/cli_bridge/bridge_server.h/.cpp

## Phase 4: User Story 2 - call round trip (P1)

- [X] T005 [US2] Test cases `callRoundTripsLikeInProcess` (same text and error flag as calling the handler directly) and `parentErrorRelayedAsIsError` in tests/qt/test_cli_bridge_server.cpp
- [X] T006 [US2] tools/call forwarding with ids `mcp-1`, `mcp-2`, ... and the `ok:false` → `isError` mapping in tests/tools/cli_bridge/bridge_server.cpp

## Phase 5: User Story 3 - nothing else reachable (P1)

- [X] T007 [US3] Test cases `unlistedToolRefusedNotForwarded` (-32602, refusal notice without input, no call op), `otherMethodsNotFound` (resources/list, prompts/list → -32601), `malformedLineParseError` (-32700), `oversizeLineRefused` (1 MiB bound), `brokenPipeEndsBridge` in tests/qt/test_cli_bridge_server.cpp
- [X] T008 [US3] Refusal paths, line bound, LocalSocketLink (QLocalSocket, 120 s wait, ends on close or malformed answer), `runToolBridge(pipe)` stdin/stdout loop, and the program tests/tools/cli_bridge/bridge_server_main.cpp (`cli_bridge_server --pipe NAME`)
- [X] T009 [US3] End-to-end case `processBridgeOverLocalPipe`: start `mg_qt_tests cli_bridge_server --pipe NAME` against a QLocalServer test host in tests/qt/test_cli_bridge_server.cpp; list and one call round-trip; closing the host ends the process with an error answer

## Phase 6: Polish

- [ ] T010 Build Release (build token) and run `test_cli_bridge_server` and `^(governance|docs)\.` (test token); record results in quickstart.md

## Dependencies

T001, T002 → all; US1 → US2 → US3 (same files). MG-1211's host reuses bridge_protocol.h.
