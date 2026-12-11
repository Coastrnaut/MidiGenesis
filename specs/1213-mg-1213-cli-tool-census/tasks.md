# Tasks: CLI tool census (MG-1213)

**Input**: specs/1213-mg-1213-cli-tool-census/ (spec, plan, research, data-model, contracts/census.md)
**Tests**: requested; before the census code.

## Phase 1: Setup

- [ ] T001 Add tools/cli_bridge/cli_tool_census.h/.cpp to `mg_cli_bridge`; add `test_cli_tool_census` to the link loop and link it with mg_mcp in tests/qt/cli_bridge.cmake

## Phase 2: User Story 1 - offered tools equal the API set (P1)

- [ ] T002 [US1] Test cases `everyRoleCensusPasses` (each built-in role's RoleToolSession tools with the in-app registry resolver -> BridgeHost -> McpBridgeServer tools/list over an in-memory link; census vs the same ClientTool definitions passes, digests equal, `tools` = count) and `plantedExtraMissingChangedFail` (names each under extra / missing / changed; a duplicate name under duplicate) in tests/qt/test_cli_tool_census.cpp
- [ ] T003 [US1] `cliToolCensus(const CensusInput&) -> Json` with digests "SHA-256 (lowercase hex) of the canonical JSON dump of {description,inputSchema,name}", name-sorted expected/offered, extra/missing/changed/duplicate, backend "cli", mock, divergences in tests/tools/cli_bridge/cli_tool_census.h/.cpp

## Phase 3: User Story 2 - the CLI offers nothing else (P1)

- [ ] T004 [US2] Test case `sessionStartToolsChecked` (exact mcp__mgcell__ names pass; an added "Bash" fails under cli_unexpected; no list -> "not_reported" and pass unaffected) in tests/qt/test_cli_tool_census.cpp, and the cli_offered / cli_unexpected logic in tests/tools/cli_bridge/cli_tool_census.cpp

## Phase 4: User Story 3 - tools used (P2)

- [ ] T005 [US3] Test case `usedToolsRecorded` (used list from a BridgeHost after two calls, in order; a planted unoffered name fails under used_not_offered) and the used logic in tests/qt/test_cli_tool_census.cpp and tests/tools/cli_bridge/cli_tool_census.cpp

## Phase 5: Polish

- [ ] T006 Test case `emptySetPasses` (plan-only: 0 tools on both sides passes) in tests/qt/test_cli_tool_census.cpp
- [ ] T007 Build Release (build token), run `test_cli_tool_census` and `^(governance|docs)\.` (test token); results into quickstart.md

## Dependencies

T001 -> all; US1 -> US2 -> US3 (same files). MG-1215 embeds the record in the cell record and covers gen-t.
