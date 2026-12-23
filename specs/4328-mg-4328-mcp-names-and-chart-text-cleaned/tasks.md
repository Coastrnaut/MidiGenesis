# Tasks: MCP tools give names and chart text only cleaned and with the right to read (MG-4328)

**Input**: Design documents from `specs/4328-mg-4328-mcp-names-and-chart-text-cleaned/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cleaned-answers.md; MG-4297 built

**Tests**: written first. They talk to the real servers as a connected assistant does.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

- [ ] T001 Reproduce on the version before this change, seen red: the chart with only `mgl.read`; the raw title of `workspace.open_project`; a comment with an address from `chart.from_score`, tests/core_standalone/mg4328_mcp_cleaned_check.cpp
- [ ] T002 Register the named tests `backlog.mg_4328.*`, tests/workspace_bridges.cmake, tests/mcp/CMakeLists.txt

## Phase 2: Foundational

- [ ] T003 The test song: path, address and line break in title, branch, reason, author, scope, part, section, theme and chart comment; a plan file and a song workspace, tests/core_standalone/mg4328_mcp_cleaned_check.cpp

## Phase 3: User Story 1 - No chart text without the right to read (P1)

**Goal**: the right holds.

**Independent Test**: a server with only `mgl.read`.

- [ ] T004 [US1] Test `chart_needs_score_read`: both tools refuse the stored song and name `score.read`; own text works; a session's restriction counts too; the audit says denied; the list and the rights answer show it (FR-001, FR-002, SC-001), tests/core_standalone/mg4328_mcp_cleaned_check.cpp
- [ ] T005 [US1] The second list of rights in registry, server, rights answer and catalog; `score.read` for the two tools, include/midigenesis/mcp/tool_registry.h, src/mcp/tool_registry.cpp, src/mcp/protocol/server.cpp, src/mcp/permissions.cpp, src/mcp/catalog.cpp, src/mcp/tools/mgl_tools.cpp

## Phase 4: User Story 2 - Paths and addresses stay on the computer (P1)

**Goal**: no planted value in any answer.

**Independent Test**: all tools of both servers.

- [ ] T006 [US2] Test `no_answer_holds_a_planted_value`: the list of tools comes from the server; each has arguments or a named exception; answers and error texts are searched as sent (FR-003, FR-004, SC-002), tests/core_standalone/mg4328_mcp_cleaned_check.cpp, tests/mcp/ws_stdio_flow_test.cpp, tests/scripts/mcp_end_to_end.cpp
- [ ] T007 [US2] Test `plain_song_same_bytes`: all answers for a plain song and chart equal those recorded before the change, apart from the root folder's name (FR-003, FR-005, SC-003), tests/core_standalone/mg4328_mcp_cleaned_check.cpp
- [ ] T018 [US2] Test `root_folder_name_is_hidden`: two root folders, one called like a person (`Ana Example`), a project in each; every tool of both servers and the error texts: that name is nowhere, both roots are "Projects folder", the ids are those of before, and both projects open by them (FR-013, SC-005), tests/core_standalone/mg4328_mcp_cleaned_check.cpp, tests/scripts/mcp_end_to_end.cpp
- [ ] T008 [US2] The names of data-model.md in the four files of tools, "Projects folder" for every root (FR-013), src/mcp/tools/workspace_tools.cpp, src/mcp/tools/edit_tools.cpp, src/mcp/tools/inspection_tools.cpp, src/mcp/tools/song_workspace_tools.cpp
- [ ] T009 [US2] Chart text cleaned with its comments; `replaced_lines`: "list of line numbers, from 1, at most 1000; missing when empty" (FR-004, FR-005, FR-006), src/orchestration/song_tools.cpp, src/mcp/tools/mgl_tools.cpp

## Phase 5: User Story 3 - The song is not damaged by it (P1)

**Goal**: no placeholder in the song.

**Independent Test**: read, change, propose, compare.

- [ ] T010 [US3] Test `no_placeholder_in_the_song`: every tool that writes, with text and names as given; the patch of a block with replaced text is refused with the words of the contract and keeps nothing (FR-008, SC-004), tests/core_standalone/mg4328_mcp_cleaned_check.cpp
- [ ] T011 [US3] Test `patch_keeps_comments`: a patch of a block with a harmless comment leaves the comment in the song (FR-005), tests/core_standalone/mg4328_mcp_cleaned_check.cpp
- [ ] T012 [US3] Test `cleaned_name_finds_its_thing`: track, section, theme and branch by the given name or id; two equal ones are refused (FR-007), tests/core_standalone/mg4328_mcp_cleaned_check.cpp
- [ ] T013 [US3] The way back for section names and the words of the refusal, src/mcp/tools/tool_support.h, src/orchestration/chart_patch.cpp

## Phase 6: Polish

- [ ] T014 [P] The MCP page (the sentence on the home folder and the user name goes; roots are called "Projects folder"), the sentence in the privacy guide, the descriptions of the tools and the generated catalog (FR-009), docs/mcp/README.md, docs/guides/privacy-security.md, src/mcp/tools/mgl_tools.cpp
- [ ] T015 The roles' texts and answers for plain songs, and the command line's answers, equal those of before (FR-010, FR-011), tests/unit/test_mcp_role_tools.cpp, tests/mcp/chart_cli_parity_check.cpp
- [ ] T016 The five planted faults of quickstart.md: each turns exactly its test red, quickstart.md
- [ ] T017 The tests of the changed areas pass with current programs; no provider contacted (FR-012), tests/mcp/ws_stdio_flow_test.cpp

## Dependencies & Execution Order

T001 to T003; then T004 before T005; T006, T007 and T018 before T008 and T009; T010 to T012 before T013; then T014 to T017.

## Parallel Example

Story 1 (T004, T005) beside T006 and T007.

## Implementation Strategy

Story 1 alone closes the open right. Stories 2 and 3 belong together.
