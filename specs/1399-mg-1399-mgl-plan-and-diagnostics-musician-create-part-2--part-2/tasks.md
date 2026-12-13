# Tasks: A composed song is named after its brief (MG-1399)

**Input**: spec.md, plan.md, contracts/compose.md. The acceptance text asks for a test.

## Phase 1: User Story 1 - the song has the name I gave it (P1)

- [X] T001 [US1] `briefTitle`: stated title, else first words: include/midigenesis/composer/brief.h, src/composer/brief.cpp (FR-002)
- [X] T002 [US1] `requestFromBrief` through the offline planner, with the composer's checks: src/composer/brief.cpp (FR-001)
- [X] T003 [US1] Option `--brief` and the title order in src/cli_ws/ws_cli.cpp (FR-001, FR-002, FR-005)

## Phase 2: User Story 2 - songs can be told apart (P1)

- [X] T004 [US2] Mark on shortened titles: src/composer/brief.cpp (FR-003)
- [X] T005 [US2] Preset name instead of the reference title: src/cli_ws/ws_cli.cpp, src/mcp/tools/song_workspace_tools.cpp (FR-004)

## Phase 3: Test and guide

- [X] T006 tests/cli/compose_title_from_brief.cmake (`cli.compose.title_from_brief`): six titles and the two long briefs (SC-001, SC-002)
- [X] T007 Describe `--brief` in docs/cli/README.md
- [ ] T008 Run the test and the reference study's tests (run deferred to the final test run) (FR-005)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006.
