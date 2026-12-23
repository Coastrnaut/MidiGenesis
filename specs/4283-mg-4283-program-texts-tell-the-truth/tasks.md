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

## Phase 6: Polish

- [ ] T016 Planted fault: the ten old texts as a patch in C:/GIT/MidiGenesis-tmp/spec-handover/planted-4283-old-texts.patch; T002, T003, T007 to T009, T013, T018, T020 and T022 must fail with it
- [ ] T017 Run the tests of quickstart.md, specs/4283-mg-4283-program-texts-tell-the-truth/quickstart.md

## Dependencies & Execution Order

In each story the tests come before the texts. The stories do not depend on each other. T009 uses the server setup of MG-4285. T016 and T017 come last.

## Parallel Example

T004, T005 and T006 touch different files, and so do T010, T011 and T012.

## Implementation Strategy

Each text can be delivered alone; story 1 first, because scripts use it.
