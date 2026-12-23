# Tasks: The program's own texts tell the truth (MG-4283)

**Input**: Design documents from `specs/4283-mg-4283-program-texts-tell-the-truth/`

**Prerequisites**: plan.md, spec.md, research.md, contracts/texts.md

**Tests**: asked for: a red test first for each text.

**A box is ticked only when a test result shows the task.**

## Phase 1: Setup

- [ ] T001 Bind MG-4283 to this folder when the id is in the ledger (lead), .autonomy/ledger.json

## Phase 2: User Story 1 - The command line's help is right (P1)

**Goal**: texts 1 to 3.

**Independent Test**: `cli.exit_codes`, `cli.mg4283.ws_help`.

- [ ] T002 [US1] Test: run the five unknown names and compare each exit code with the line of the help; code 1 is named, tests/cli/exit_codes.cmake
- [ ] T003 [US1] Test: the help of `midigenesis_ws` names both exceptions and code 9 and has no "(offline"; the help of `midigenesis_ws_mcp` names every song tool that the running server lists, tests/cli/ws_usage_truth.cmake and tests/cli/CMakeLists.txt
- [ ] T004 [P] [US1] Text 1, src/cli/main.cpp
- [ ] T005 [P] [US1] Text 2 and the comment that says the same, src/cli_ws/ws_cli.cpp and src/cli_ws/main.cpp
- [ ] T006 [P] [US1] Text 3, src/cli_ws/mcp_main.cpp

## Phase 3: User Story 2 - A message tells me what I can really do (P1)

**Goal**: texts 4 to 6.

**Independent Test**: `test_resilience`, `test_transcripts_message`, `mcp.mg4283.approval_sentence`.

- [ ] T007 [P] [US2] Test: the rate-limit advice has no "MidiGenesis waits" and no "retries", tests/unit/test_resilience.cpp
- [ ] T008 [P] [US2] Test: choose Tools > Transcripts in the window and read the status bar; the panel and the group that the message names exist, tests/gui/test_transcripts_message.cpp (the build finds it by its place)
- [ ] T009 [P] [US2] Test: a real `edit.apply` call and its `approval` sentence, tests/core_standalone/mcp_late_answer_check.cpp and tests/mcp/CMakeLists.txt
- [ ] T010 [P] [US2] Text 4, src/ai/provider/resilience.cpp
- [ ] T011 [P] [US2] Text 5, src/gui/mainwindow.cpp
- [ ] T012 [P] [US2] Text 6, src/mcp/tools/edit_tools.cpp

## Phase 4: User Story 3 - The SOUND warning covers both cases (P2)

**Goal**: text 7.

**Independent Test**: `cli.chart_sound_programs`.

- [ ] T013 [US3] Test: the four cases of contracts/texts.md on one chart with and without the option; the exported bytes stay, tests/cli/chart_sound_programs.cmake
- [ ] T014 [US3] The two wordings of the reader, src/mgl/chart_reader.cpp
- [ ] T015 [US3] The wording for a program number that is not used in an export with the option, src/mgl/chart_expand.cpp and include/midigenesis/mgl/chart.h

## Phase 5: Texts 8 to 10, added by the lead

**Independent Test**: `cli.exit_codes`, `backlog.cap_0262.ac02_mgl_usage_equals_readme`, `core.workspace_archive_import_standalone`, `mcp.mg4283.full_storage`.

- [ ] T018 [US1] Test: the usage of `midigenesis mgl` names the three options of `compile`, tests/cli/exit_codes.cmake
- [ ] T019 [US1] Text 8 in both places, src/cli/mgl_cli.cpp and docs/mgl/README.md
- [ ] T020 [P] [US2] Test: the refusal of a bzip2 entry names stored and DEFLATE entries, tests/core_standalone/workspace_archive_import_check.cpp
- [ ] T021 [P] [US2] Text 9, src/workspace/archive_import.cpp and src/workspace/archive_container.cpp
- [ ] T022 [P] [US2] Test: fill a session with proposals, read the refusal and follow it, tests/core_standalone/mcp_late_answer_check.cpp and tests/mcp/CMakeLists.txt
- [ ] T023 [P] [US2] Text 10, src/mcp/workspace.cpp
- [ ] T036 [P] [US2] Test: the two functions of the archive container that read one entry refuse bzip2 and name stored and DEFLATE entries, tests/core_standalone/workspace_archive_import_check.cpp

## Phase 6: User Story 4 - The AI client is told what a tool really gives and changes (P1)

**Goal**: texts 11 to 20.

**Independent Test**: `mcp.mg4283.ai_texts`, `mcp.mg4283.role_texts`, `cli.mg4283.ws_help`.

- [ ] T024 [US4] Test: a real server of each kind; the introduction in both forms of the protocol, the descriptions of the nine tools in its list, and the refusal of `song.merge` without the grant, tests/core_standalone/mcp_texts_check.cpp and tests/mcp/CMakeLists.txt
- [ ] T025 [US4] Test: the help of `midigenesis_ws_mcp` says that nobody is asked again, tests/cli/ws_usage_truth.cmake
- [ ] T026 [P] [US4] Texts 11 and 15, src/mcp/tools/song_workspace_tools.cpp
- [ ] T027 [P] [US4] Text 12, src/mcp/tools/export_tools.cpp and src/mcp/tools/edit_tools.cpp
- [ ] T028 [P] [US4] Texts 13 and 16, src/mcp/tools/workspace_tools.cpp
- [ ] T029 [P] [US4] Texts 14 and 17, src/mcp/tools/mgl_tools.cpp and src/mcp/tools/memory_tools.cpp
- [ ] T030 [US4] Texts 18 and 19 with the three recorded introductions, src/mcp/protocol/server.cpp and tests/fixtures/mcp/interop/
- [ ] T031 [P] [US4] Text 20, src/cli_ws/mcp_main.cpp
- [ ] T037 [US4] Test: every tool text that a role of the studio is sent, in both bindings and both content scopes, has the recorded hash, tests/core_standalone/role_tool_texts_check.cpp, tests/fixtures/mcp/role-tool-texts.tsv and tests/mcp/CMakeLists.txt
- [ ] T038 [US4] A role keeps the old texts of `chart.from_score` and `song.history`, src/mcp/tools/role_tools.cpp

## Phase 7: User Story 5 - The advice for a song batch works and names its price (P2)

**Goal**: texts 21 and 22.

**Independent Test**: `core.factory_run`, `cli.factory_cli_route`, `cli.mg4283.ws_help`.

- [ ] T032 [US5] Test: the advice for a declined song names a new plan and no rerun, tests/core_standalone/factory_run_check.cpp and tests/cli/factory/test_factory_cli_route.cpp; the help of `factory`, tests/cli/ws_usage_truth.cmake
- [ ] T033 [P] [US5] Text 21, src/ai/factory/factory_run.cpp
- [ ] T034 [P] [US5] Text 22, src/cli/factory_batch_cli.cpp

## Phase 8: Polish

- [ ] T035 Make both recorded tool lists anew with the built program, not by hand, and check that nine descriptions differ (quickstart.md, step 2), tests/fixtures/mcp/interop/tools.catalog.txt and tests/cli/studio/toolsafety/census.golden.json
- [ ] T016 Planted fault: the old texts as a patch in C:/GIT/MidiGenesis-tmp/spec-handover/planted-4283-old-texts.patch; T002, T003, T007 to T009, T013, T018, T020, T022, T024, T025, T032 and T036 must fail with it
- [ ] T039 Planted fault: the new texts in a role's request, as a patch in C:/GIT/MidiGenesis-tmp/spec-handover/planted-4283-role-texts-change.patch; T037 must fail with it
- [ ] T017 Run the tests of quickstart.md, specs/4283-mg-4283-program-texts-tell-the-truth/quickstart.md

## Dependencies & Execution Order

In each story the tests come before the texts. The stories do not depend on each other. T009 uses the server setup of MG-4285. T037 before T038. T035 comes after the build; T016, T039
and T017 come last.

## Parallel Example

T004, T005 and T006 touch different files, and so do T010, T011 and T012.

## Implementation Strategy

Each text can be delivered alone; story 1 first, because scripts use it.
