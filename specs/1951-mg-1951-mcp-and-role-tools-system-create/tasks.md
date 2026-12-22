# Tasks: MG-1951 MCP and role tools, system: create

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/cache-hints.md](contracts/cache-hints.md)

## Phase 1: User Story 1 - clients know how long the catalogue stays valid (P1)

**Independent test**: mcp.discovery_cache_hints and its planted variant; interop goldens.

- [X] T001 [US1] In src/mcp/protocol/server.cpp call cacheHints on the server/discover result (personal false) and the tools/list result (personal false; cacheScope "private" with ttlMs 3600000 when options_.songWorkspace is bound)
- [X] T002 [US1] Write tests/core_standalone/discovery_cache_hints_check.cpp: modes hints / hints-planted; modern discover and tools/list carry ttlMs 3600000 and cacheScope public; legacy tools/list has neither; song host tools/list is private; planted strips the hints from the replies and must be caught
- [X] T003 [US1] Register mcp.discovery_cache_hints(+_planted) in tests/mcp/CMakeLists.txt; add sorted rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T004 [US1] Regenerate tests/fixtures/mcp/interop goldens with `cmake/goldens_update.cmake` CLASS=mcp and review the diff holds only ttlMs/cacheScope on discover and tools/list results

## Phase 2: Polish

- [ ] T005 Build mg_core_tests and midigenesis_mcp; run `^mcp\.`, `^core\.mcp_` and `^governance\.(interface_index|r6_test_honesty)$`
- [ ] T006 Delete specs/1951-mg-1951-mcp-and-role-tools-system-create/RESUME.md in the last commit of MG-1951

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006. MVP is US1.
