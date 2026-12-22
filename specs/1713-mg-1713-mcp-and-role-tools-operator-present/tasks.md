# Tasks: MG-1713 MCP and role tools, operator: present

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/messages.md](contracts/messages.md)

## Phase 1: User Story 1 - a tool error reads once (P1)

**Independent test**: backlog.cap_0258.ac01_tool_error_message_once.

- [X] T001 [US1] In src/mcp/tool_registry.cpp make errorOutcome set text to the message, plus "\n<path>" when a path is given (structured issue unchanged)
- [X] T002 [US1] Mode `error-once` in tests/core_standalone/ws_host_messages_check.cpp: a failing builtin tool call (score.summary on an unknown project) and a failing song tool call; each message's first line occurs once in the text; an invalid-arguments call keeps its lead line and issue lines

## Phase 2: User Story 3 - a refused proposal names its flag (P2)

**Independent test**: backlog.cap_0258.ac04_refusal_names_grant_propose and its planted variant.

- [X] T003 [US3] Add `std::string permissionHint` (default: the existing sentence) to ServerOptions in include/midigenesis/mcp/server.h; use it in src/mcp/protocol/server.cpp when the missing capabilities include candidate.write
- [X] T004 [US3] Declare/define `songHostPermissionHint()` in include/midigenesis/mcp/song_workspace.h and src/mcp/tools/song_workspace_tools.cpp; set it in src/cli_ws/mcp_main.cpp
- [X] T005 [US3] Modes `refusal-hint` / `refusal-hint-planted` in tests/core_standalone/ws_host_messages_check.cpp (planted host keeps the default hint)

## Phase 3: User Story 2 - a missing option value is named (P2)

**Independent test**: backlog.cap_0258.ac03_ws_mcp_option_needs_value.

- [X] T006 [US2] In src/cli_ws/mcp_main.cpp refuse `--workspace`/`--grant-merge` with no value, an empty value or a value starting with `--`: stderr "midigenesis_ws_mcp: <option> needs a value", return 2
- [X] T007 [US2] Write tests/scripts/ws_mcp_option_value_check.cpp (mg_test_harness): 4 launches, each exit 2 with the message

## Phase 4: Polish

- [X] T008 Register the tests in tests/mcp/CMakeLists.txt (AC-3 under the Qt host condition); core-step tsv and honesty-reasons rows as needed
- [ ] T009 Build mg_core_tests and midigenesis_ws_mcp; run `^backlog\.cap_0258\.`, `^mcp\.`, `^core\.mcp_`, ws_cli tests and `^governance\.(interface_index|r6_test_honesty)$`
- [ ] T010 Delete specs/1713-mg-1713-mcp-and-role-tools-operator-present/RESUME.md in the last commit of MG-1713

## Dependencies

US1 (T001-T002), US3 (T003-T005), US2 (T006-T007) are independent; T008-T010 last. MVP: US1.
