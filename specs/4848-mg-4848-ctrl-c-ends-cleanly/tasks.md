# Tasks: Ctrl+C ends a song factory run without losing a paid answer

**Input**: Design documents from `specs/4848-mg-4848-ctrl-c-ends-cleanly/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/stop-key.md

**Tests**: wanted by the brief, each with a plant that must turn it red.

## Phase 1: Setup

- [ ] T001 Merge the stop request of MG-4852 (`RunControl`) into the branch; include/midigenesis/ai/factory/factory_run.h has it

## Phase 2: Foundational

- [ ] T002 Declare `StopKey` (stop flag, two texts, `asked()`, `endNow()`) in include/midigenesis/core/platform.h
- [ ] T003 [P] Handle Ctrl+C, Ctrl+Break and the closing of the console in src/platform/platform_windows.cpp (FR-001, FR-004)
- [ ] T004 [P] Handle SIGINT, SIGHUP and SIGTERM in src/platform/platform_posix.cpp; an ignored signal stays ignored
- [ ] T005 [P] Write src/qt/stop_key_child.h: a started program doesn't get the key (FR-002)

## Phase 3: User Story 1 - One Ctrl+C stops after the song that is being written (P1)

**Goal**: the song under way is stored, nothing further is sent.

**Independent Test**: three songs, one press during song 1.

- [ ] T006 [US1] Hold the key around run, rerun and interleave in src/cli/factory_batch_cli.cpp and pass its stop to the runner (FR-001)
- [ ] T007 [US1] Start Claude Code and its short questions with src/qt/stop_key_child.h in src/qt/claude_cli.cpp and src/qt/cli_studio_route.cpp (FR-002)
- [ ] T008 [US1] Let the waits of src/ai/factory/factory_run.cpp and src/cli_ws/factory_host.cpp look at the stop (FR-006)
- [ ] T009 [US1] Say at the end that the same command goes on, in src/cli/factory_batch_cli.cpp (FR-010)
- [ ] T010 [US1] Add an answer that waits for a file to tests/tools/fake_claude_cli.cpp
- [ ] T011 [US1] Test one press, the restart, and an interleave in tests/cli/factory/test_factory_stop_key.cpp (SC-001)
- [ ] T012 [P] [US1] Test the waits in tests/core_standalone/factory_ended_now_check.cpp (SC-004)

## Phase 4: User Story 2 - A second Ctrl+C, or closing the window, ends at once (P1)

**Goal**: the run ends now and the record is true.

**Independent Test**: two presses while the stand-in never answers.

- [ ] T013 [US2] End the process tree at once with the code `cli.ended_now` in src/qt/claude_cli.cpp (FR-004, FR-005)
- [ ] T014 [US2] Record `cli.ended_now` as uncertain, class `ended_now`, in src/ai/factory/factory_run.cpp (FR-005, FR-009)
- [ ] T015 [US2] Test two presses, Ctrl+Break, a whole answer that had come (FR-005) and the restart (FR-007) in tests/cli/factory/test_factory_stop_key.cpp (SC-002, SC-003)
- [ ] T016 [P] [US2] Test the class of an ended song in tests/core_standalone/factory_ended_now_check.cpp

## Phase 5: User Story 3 - The start says how to stop (P2)

**Goal**: the person knows the key before it is needed.

**Independent Test**: the first lines of a run.

- [ ] T017 [US3] Print the start text on the error channel in src/cli/factory_batch_cli.cpp (FR-008)
- [ ] T018 [US3] Test the texts and the unchanged standard output in tests/cli/factory/test_factory_stop_key.cpp (FR-003, FR-008)

## Phase 6: Polish

- [ ] T019 [P] Describe the key in docs/cli/README.md
- [ ] T020 Register both tests in tests/cli/CMakeLists.txt and tests/core/CMakeLists.txt
- [ ] T021 Make the plants of SC-005 and run them: each red alone, green without
- [ ] T022 State for the three named loops what each can send, in the spec.md of this feature (FR-011)
- [ ] T023 Check the closing of a real console window by hand on Windows, with the fake program only, as in quickstart.md

## Phase 7: After the outside readings of 2026-12-26

- [ ] T024 [US2] `ChildTree` in src/qt/stop_key_child.h: a console of its own that isn't shown, and an end for the whole tree, used for the song and for every question in src/qt/claude_cli.cpp and src/qt/cli_studio_route.cpp (FR-002, FR-004)
- [ ] T025 [US2] Kinds of press, the held key, a second closing, and the end of the started programs at the third press and the time limit in src/platform/platform.cpp, platform_posix.cpp and platform_windows.cpp (FR-004, FR-012)
- [ ] T026 [US2] The result line decides, in src/qt/claude_cli.cpp; test endedAsItEnds in tests/qt/test_claude_cli_invoker.cpp (FR-005)
- [ ] T027 [US2] A stop for the only song, a rerun, an interleave and an end before the first song, in src/ai/factory/factory_run.cpp, factory_interleave.cpp and src/cli/factory_batch_cli.cpp (FR-013)
- [ ] T028 [US1] The last lines for a run and for a rerun in src/cli/factory_batch_cli.cpp (FR-010)
- [ ] T029 [US2] Tests: held key, third press, time limit, two closings, help, usage, rerun and interleave in tests/cli/factory/test_factory_stop_key.cpp and tests/core_standalone/factory_ended_now_check.cpp

- [ ] T030 [US2] Tests: the hard end of the real command, an output that nobody reads (with SIGPIPE in src/platform/platform_posix.cpp), and the booking of an ended song (FR-009, SC-006) in tests/cli/factory/test_factory_stop_key.cpp and tests/core_standalone/factory_ended_now_check.cpp

## Dependencies & Execution Order

Phase 2 before all stories. US1 before US2 (the second press needs the first). US3 needs T006. T021 and T023 need a build. T024 to T030 before T021.

**Parallel**: T003, T004 and T005; T012 beside T011; T016 beside T015.

## Implementation Strategy

US1 alone already keeps the paid answer; US2 and US3 follow in the same part.
