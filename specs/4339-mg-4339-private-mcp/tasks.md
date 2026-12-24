# Tasks: Connected assistants get nothing of a marked song (MG-4339)

**Input**: Design documents from `specs/4339-mg-4339-private-mcp/` and the shared contracts of `specs/4303-mg-4303-private-marks/`

**Tests**: required and written first. "PF": the patch `planted-4303-*.patch` that must make exactly this test fail; its log is named beside the tick.

## Phase 1: User Story 1 - the assistant can't read a marked song (P1)

**Independent test**: `ctest -R "^private\.route\.r12_song"`

- [ ] T001 [US1] Test `private.route.r12_song` in `tests/mcp/private_marks_mcp_check.cpp` over stdio: every tool and resource of the running list, a mark set during the connection, a song without marks; PF: one tool is left out of the check
- [ ] T002 [US1] One question before each tool and resource, before every other check, and the list of tools without song content, in `src/mcp/protocol/server.cpp`, `include/midigenesis/mcp/server.h`, `src/mcp/resources.cpp`
- [ ] T003 [US1] The source of the bound song's marks in `src/cli_ws/mcp_main.cpp`
- [ ] T004 [US1] The refused attempt with its real reason in the local record in `src/mcp/protocol/server.cpp`

## Phase 2: User Story 2 - a plan file from a marked song isn't offered (P2)

- [X] T005 [US2] Test `private.route.r12_files` in `tests/mcp/private_marks_mcp_check.cpp`; PF: the list names the file (reader PL, 2026-12-24: plant log spec-handover/MG-4339-plants-run-2026-12-24/planted-4303-route-r12-files.log: only private.route.r12_files fails; baseline-09372f2d.log 3 of 3 passed)
- [ ] T006 [US2] The fixed line in `src/mcp/workspace.cpp` and `src/mcp/tools/workspace_tools.cpp`

## Phase 3: Closing

- [ ] T007 Run these tests and all MCP tests; name the logs here
- [ ] T008 Apply each PF, run, name log and line here
- [ ] T009 Converge: FR and SC with file and line or test

**Dependencies**: MG-4303 first; T001 before T002; T005 before T006.

## Coverage

| Item | Tasks | Test |
|---|---|---|
| FR-001, FR-003, FR-004, SC-001, SC-002 | T001 to T003 | `private.route.r12_song` |
| FR-002 | T005, T006 | `private.route.r12_files` |
| FR-005 | T004 | `private.route.r12_song` |
| FR-006 | T007 | existing MCP tests |
| SC-003 | T008 | logs |
