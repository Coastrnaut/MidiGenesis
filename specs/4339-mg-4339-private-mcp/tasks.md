# Tasks: Connected assistants get nothing of a marked song (MG-4339)

**Input**: Design documents from `specs/4339-mg-4339-private-mcp/` and the shared contracts of `specs/4303-mg-4303-private-marks/`

**Tests**: required and written first. "PF": the patch `planted-4303-*.patch` that must make exactly this test fail; its log is named beside the tick.

## Phase 1: User Story 1 - the assistant can't read a marked song (P1)

**Independent test**: `ctest -R "^private\.route\.r12_song"`

- [x] T001 [US1] Test `private.route.r12_song` in `tests/mcp/private_marks_mcp_check.cpp` over stdio: every tool and resource of the running list, a mark set during the connection, a song without marks; PF: one tool is left out of the check (gate 4c review 2026-12-25: private.route.r12_song passed in gate 4c; its PF (a tool left out of the list) is planted-4303-route-r12-list: only private.route.r12_song failed, spec-handover/MG-4339-plants-run-2026-12-24/planted-4303-route-r12-list.log)
- [X] T002 [US1] One question before each tool and resource, before every other check, and the list of tools without song content, in `src/mcp/protocol/server.cpp`, `include/midigenesis/mcp/server.h`, `src/mcp/resources.cpp` (reader tick02, 2026-12-24: src/mcp/protocol/server.cpp:234, :292-304, :345-352; include/midigenesis/mcp/server.h:64, :89)
- [X] T003 [US1] The source of the bound song's marks in `src/cli_ws/mcp_main.cpp` (reader tick02, 2026-12-24: src/cli_ws/mcp_main.cpp:351; src/mcp/protocol/server.cpp:300)
- [X] T004 [US1] The refused attempt with its real reason in the local record in `src/mcp/protocol/server.cpp` (reader tick02, 2026-12-24: src/mcp/protocol/server.cpp:347-350; private.route.r12_song Passed)

## Phase 2: User Story 2 - a plan file from a marked song isn't offered (P2)

- [X] T005 [US2] Test `private.route.r12_files` in `tests/mcp/private_marks_mcp_check.cpp`; PF: the list names the file (reader PL, 2026-12-24: plant log spec-handover/MG-4339-plants-run-2026-12-24/planted-4303-route-r12-files.log: only private.route.r12_files fails; baseline-09372f2d.log 3 of 3 passed)
- [X] T006 [US2] The fixed line in `src/mcp/workspace.cpp` and `src/mcp/tools/workspace_tools.cpp` (reader tick02, 2026-12-24: src/mcp/workspace.cpp:157-163, :200, :233-234; private.route.r12_files Passed)

## Phase 3: Closing

- [X] T007 Run these tests and all MCP tests; name the logs here (reader tick02, 2026-12-24: .autonomy/evidence/MG-1807/20261224T082002Z/test-product.log: private.route.r12_song, r12_song_states, r12_files and 68 of 69 mcp.* Passed, mcp.export_musicxml_xsd Skipped)
- [x] T008 Apply each PF, run, name log and line here (gate 4c review 2026-12-25: spec-handover/MG-4339-plants-run-2026-12-24/results.tsv: r12-song, r12-late and r12-list made private.route.r12_song fail, r12-files made only private.route.r12_files fail (logs beside each row; baseline-09372f2d.log green); the r12-song plant also failed the sibling case private.route.r12_song_states of the same check program)
- [X] T009 Converge: FR and SC with file and line or test (reader tick02, 2026-12-24: specs/4339-mg-4339-private-mcp/converge.md)

**Dependencies**: MG-4303 first; T001 before T002; T005 before T006.

## Coverage

| Item | Tasks | Test |
|---|---|---|
| FR-001, FR-003, FR-004, SC-001, SC-002 | T001 to T003 | `private.route.r12_song` |
| FR-002 | T005, T006 | `private.route.r12_files` |
| FR-005 | T004 | `private.route.r12_song` |
| FR-006 | T007 | existing MCP tests |
| SC-003 | T008 | logs |
