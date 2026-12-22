# Tasks: Song workspace tool server over stdio end to end (W7-106, MG-3839)

**Input**: Design documents from `specs/3839-mg-3839-mg-2199-stdio-tool-server-flow/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/flow-checker.md, quickstart.md

## Phase 1: Setup

- [X] T001 Register the test program and CTest `mcp.ws_stdio_flow` (mg_qt_tests runner, Qt builds with `midigenesis_ws_mcp` only, compile definitions for the paths of `midigenesis_ws_mcp` and `mg_core_tests`, PATH with the Qt bin folder, `QT_QPA_PLATFORM=offscreen`, `QT_PLUGIN_PATH`, TIMEOUT 300, not RUN_SERIAL) in tests/mcp/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Write the workspace fixture (one track "Lead", four unlocked notes, committed on `main`, lock released before the server starts) in tests/mcp/ws_stdio_flow_test.cpp
- [X] T003 Write the interactive flow checker (QProcess, one request then wait up to 20 s for the reply with the same id, input kept open; close input, `waitForFinished(15000)`, kill only that process on timeout; returns FlowResult step and reason per contracts/flow-checker.md) in tests/mcp/ws_stdio_flow_test.cpp

## Phase 3: User Story 1 - real server end to end (P1)

**Goal**: the real program passes all 7 steps. **Independent test**: the `realServerFlow` test function.

- [X] T004 [US1] Add the steps initialize, tools/list, song.read (revision token, branch main, 4 notes, score) and song.propose (first note +2, candidate revision, 64-hex hash, non-main branch, base revision = token) to the checker in tests/mcp/ws_stdio_flow_test.cpp
- [X] T005 [US1] Add the exit step (code 0, exactly 4 reply lines on stdout) and the reopen step (main token unchanged, candidate on a draft branch authored `agent:assistant`) in tests/mcp/ws_stdio_flow_test.cpp
- [X] T006 [US1] Add test function `realServerFlow` running the checker on `midigenesis_ws_mcp --workspace <dir> --grant-propose` and requiring ok in tests/mcp/ws_stdio_flow_test.cpp

## Phase 4: User Story 2 - planted wrong reply and hang (P1)

**Goal**: the checker fails at the named step on every planted mode and passes on the faithful relay.
**Independent test**: the `plantedFaults` data-driven test function.

- [X] T007 [US2] Add test function `faithfulRelay` (stand-in mode `relay`, must pass) in tests/mcp/ws_stdio_flow_test.cpp
- [X] T008 [US2] Add data-driven test function `plantedFaults` with rows `relay-empty=song.read` → song.read, `relay-error=song.propose` → song.propose, `eof` → initialize, `relay-hang` → exit, `relay-noise` → exit, each on a fresh workspace, requiring failure at that step in tests/mcp/ws_stdio_flow_test.cpp

## Phase 5: Polish

- [X] T009 Mark W7-106 covered with test `mcp.ws_stdio_flow` and a note of what it drives in tests/docs/user_flows/user-flows.tsv
- [X] T010 Build `mg_qt_tests mg_core_tests midigenesis_ws_mcp` through the build token and run `^(mcp\.ws_stdio_flow|docs\.user_flows|mcp\.stdio_.*|governance\.(interface_index|r6_test_honesty))$` through the test token; record results in specs/3839-mg-3839-mg-2199-stdio-tool-server-flow/quickstart.md Evidence

## Dependencies

T001 → T002 → T003 → US1 (T004 → T005 → T006) → US2 (T007, T008) → T009 → T010. US2 reuses the checker of US1.

## Parallel opportunities

T009 (TSV) can be written beside T004..T008 (different file).

## Implementation strategy

MVP is US1 (real flow); US2 makes the pass meaningful (AC-1 planted faults) and is required before merge.
