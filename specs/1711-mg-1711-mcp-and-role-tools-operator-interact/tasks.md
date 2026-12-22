# Tasks: MG-1711 MCP and role tools, operator: interact

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/listing.md](contracts/listing.md)

## Phase 1: Foundational

- [X] T001 Add `std::set<std::string, std::less<>> unlistedTools` (default empty; "names left out of tools/list, still dispatched") to ServerOptions in include/midigenesis/mcp/server.h
- [X] T002 Filter tools/list by options_.unlistedTools in src/mcp/protocol/server.cpp (calls untouched)

## Phase 2: User Story 1 - assistant only sees usable tools (P1)

**Independent test**: backlog.cap_0256.ac01_hide_propose_tool_without_grant and its planted variant.

- [X] T003 [US1] Declare `songHostUnlistedTools(bool proposeGranted)` in include/midigenesis/mcp/song_workspace.h and define it in src/mcp/tools/song_workspace_tools.cpp (returns {"song.compose_draft", "song.propose"} without the grant, empty with it)
- [X] T004 [US1] Set `options.unlistedTools = songHostUnlistedTools(propose)` in src/cli_ws/mcp_main.cpp (shared with slot 3; one line)
- [X] T005 [US1] Write tests/core_standalone/ws_host_listing_check.cpp: modes hide / hide-planted; tools/list without grant lacks song.propose and song.compose_draft and has song.info, song.read, song.history; with grant lists both; ungranted call refused naming candidate.write
- [X] T006 [US1] Register the check and tests backlog.cap_0256.ac01_hide_propose_tool_without_grant(+_planted) in tests/mcp/CMakeLists.txt; add rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv and tests/r6/end_user_paths/honesty-reasons.json as needed

## Phase 3: Polish

- [X] T007 Build mg_core_tests, run `^backlog\.cap_0256\.`, `^mcp\.`, ws_cli tests and `^governance\.(interface_index|r6_test_honesty)$`
- [ ] T008 Delete specs/1711-mg-1711-mcp-and-role-tools-operator-interact/RESUME.md in the last commit of MG-1711

## Dependencies

T001 -> T002 -> T003 -> T004/T005 -> T006 -> T007 -> T008. MVP is US1 (the only story).
