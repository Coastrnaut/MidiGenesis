# Tasks: A dead runner's empty lock file blocks no usage reading

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/waiting-line.md](contracts/waiting-line.md)

**Boxes**: ticked from a test log or from the outside reader's report, with the source named. "Reader" is agent a8ad4ef11ed37e859, `C:/GIT/MidiGenesis-tmp/slot4-next/reader-5236.txt`. "Green log" is `C:/GIT/MidiGenesis-tmp/slot4-next/green5236-9127ac331d-ctest.log`.

## Phase 1: Setup

- [x] T001 Register `cli.factory_usage_lock_leftover` in tests/cli/CMakeLists.txt (program, `MG_WS_EXE`, `MG_FAKE_CLAUDE`, TIMEOUT 600) (reader)

## Phase 2: Foundational

(none)

## Phase 3: User Story 1 - The next run goes on after a runner died (P1)

**Goal**: an empty lock file that nobody holds stops no reading. **Independent test**: parts A, B, D and F of the new test, and the write lock test.

- [x] T002 [US1] Write parts A (old), B (just made), D (time ahead) and F (two runs at one file) in tests/cli/factory/test_factory_usage_lock_leftover.cpp (A, B, D: reader; F: the green log only. After the reader's converge F looks 3 s longer for a second reading)
- [x] T003 [P] [US1] Write the write lock test (an old empty file is taken, one that is held open stays) in tests/qt/test_claude_cli_usage_reader.cpp (reader)
- [x] T004 [US1] Show T002 and T003 red on the code before the repair: `C:/GIT/MidiGenesis-tmp/slot4-next/red5236-08c2f3d2c3-ctest.log`, product code of 219de4ee7d with the tests of 08c2f3d2c3 (reader, in converge.md). Part F came later and was not run on the old code
- [x] T005 [US1] Write the class in src/qt/usage_lock.h (reader)
- [x] T006 [US1] Use it at all eight places in src/qt/cli_studio_route.cpp; `setStaleLockTime` is left only in src/qt/usage_lock.h (reader)

## Phase 4: User Story 2 - Two programs never read or send at once (P1)

**Goal**: a living holder never loses its lock. **Independent test**: parts C and E.

- [x] T007 [US2] Write parts C (a second program holds an empty file) and E (a second program holds the lock as today's program does), and the check for Linux and macOS, in tests/cli/factory/test_factory_usage_lock_leftover.cpp (reader; the check for Linux and macOS has not run)

## Phase 5: User Story 3 - The run says what it waits for (P2)

**Goal**: one line after 5 seconds. **Independent test**: the line in parts C and E, none in A. A commit of its own.

- [x] T008 [US3] Add `setUsageWaitNote` to include/midigenesis/qt/cli_studio_route.h and call it once per reading in src/qt/cli_studio_route.cpp (reader)
- [x] T009 [US3] Print the line in src/cli_ws/factory_host.cpp; check it in tests/cli/factory/test_factory_usage_lock_leftover.cpp (reader)

## Phase 6: Polish

- [x] T010 Two sentences about the leftover file and the line in docs/cli/README.md (reader)
- [x] T011 Green: the new test, the usage reader, the factory and the Stop tests (green log: 106 of 106 passed at 9127ac331d)
- [x] T012 `cli.factory_unsaved_two_jobs` alone, 150 times, no red run (`C:/GIT/MidiGenesis-tmp/slot4-next/hang/repaired/summary.tsv`: 150 of 150 green with the program of 9127ac331d, 14.7 to 52.1 seconds each)
- [x] T013 Outside reading of the spec folder and the change (reader, two readings: 72a4ddf2a5 and 863b348d83)

## Dependencies

T001 before T002. T002, T003 and T007 before T004. T004 before T005 and T006. T006 before T008. T011 needs all code. T012 needs T011.

## Parallel work

T003 beside T002 (other file).

## Strategy

Stories 1 and 2 belong together: taking over without the check of the living holder must never be delivered alone. Story 3 can be left out by dropping its commit.
