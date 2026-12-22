# Tasks: MG-2215 Bounded standard-input request read

**Input**: Design documents from `specs/2215-mg-2215-rs-014-residual-cmdcommand-src-cli-ws-ws-cli-cpp-1603-1605-r/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/request-read.md

**Tests**: requested by the spec (acceptance test `backlog.cap_0574.ac01_bound_stdin_request_read` with a planted fault).

## Phase 1: Setup

- [ ] T001 Confirm the studio sources glob (src/cli/studio/studio_sources.cmake) picks up a new `studio_request_read.cpp` and that mg_ws_cli links mg_studio_cli (src/cli_ws/CMakeLists.txt); no CMake source edit needed

## Phase 2: Foundational (blocks both stories)

- [ ] T002 Create src/cli/studio/studio_request_read.h: `enum class RequestReadOutcome {complete, oversize, timeout}`, `struct RequestRead {RequestReadOutcome outcome; std::string text;}`, `inline constexpr int kRequestReadSeconds = 30`, `RequestRead readBoundedRequest(std::istream&, std::size_t maxBytes, std::chrono::milliseconds limit)`, `bool requestReaderAbandoned()`; size limit "1,048,576 bytes inclusive", "oversize wins when both happen together", text empty unless complete (data-model.md)
- [ ] T003 Implement src/cli/studio/studio_request_read.cpp: worker thread reads chunks of at most 64 KiB, never more than maxBytes + 1 in total, into shared state (mutex, condition variable); a read error counts as end of input; caller waits until done or the limit; on timeout the worker is detached (it owns the shared state) and the process-wide abandoned flag is set; partial bytes discarded (FR-008); no Qt
- [ ] T004 Add the shared refusal texts next to the helper: `ws.command.timeout` "the request did not arrive on standard input within 30 seconds; nothing was executed" (contracts/request-read.md)

## Phase 3: User Story 1 - oversize piped request refused at the limit (P1)

**Goal**: both routes stop at 1 MiB + 1 byte without end of input. **Independent test**: stalled oversize stream refused with `ws.command.size`, exit 4, head unchanged.

- [ ] T005 [US1] Use readBoundedRequest for `--request -` in cmdCommand, src/cli_ws/ws_cli.cpp (before any store is opened; oversize -> existing `ws.command.size` refusal, exit 4)
- [ ] T006 [US1] Use readBoundedRequest for `--request -` in src/cli/studio/studio_core.cpp (oversize -> existing `ws.command.size`)
- [ ] T007 [US1] Acceptance test tests/cli/studio/core/test_mg2215_bound_stdin.cpp (mg_qt_tests program `mg2215_bound_stdin`, links mg_ws_cli): a stream that delivers 1 MiB + 1 byte and then blocks; `midigenesis_ws command DIR --request -` and `studio --request - --project DIR --json` both return `ws.command.size` exit 4 in under 5 s; workspace head and version count unchanged; register `backlog.cap_0574.ac01_bound_stdin_request_read` in tests/cli/CMakeLists.txt (TIMEOUT 120, offscreen env)

## Phase 4: User Story 2 - stalled request refused at the time limit (P1)

**Goal**: a stalled read is refused with `ws.command.timeout` after 30 s. **Independent test**: partial-then-stall stream.

- [ ] T008 [US2] Map RequestReadOutcome::timeout to `ws.command.timeout` (exit 4) in src/cli_ws/ws_cli.cpp and src/cli/studio/studio_core.cpp
- [ ] T009 [US2] Flush standard output/error and `std::_Exit(code)` when requestReaderAbandoned() in src/cli_ws/main.cpp and src/cli/studio/studio_core_host_main.cpp (FR-007)
- [ ] T010 [US2] Qt-free check mode `request_read` in tests/cli/studio/core/studio_core_check.cpp: helper cases (normal -> complete with exact text; exactly 1 MiB then end -> complete; 1 MiB + 1 then stall -> oversize; partial then stall with a 300 ms limit -> timeout and empty text; slow drip past the limit -> timeout) and the 30 s CLI case through studio::run with a partial-then-stall stream (refused `ws.command.timeout`, exit 4, elapsed 30-40 s); register `core.r6_studio_request_read` in tests/core/CMakeLists.txt (TIMEOUT 300)

## Phase 5: Polish

- [ ] T011 Document the two limits and `ws.command.timeout` in docs/cli/README.md (studio "Start here" list and the `command` usage line in src/cli_ws/ws_cli.cpp)
- [ ] T012 Add gate core-step rows for new tests the core filter drops (tests/governance/gate_core_step/core-step-dropped-tests.tsv) and honesty reasons if a PASS_REGULAR_EXPRESSION driver is new (tests/r6/end_user_paths/honesty-reasons.json); regenerate the interface index if needed
- [ ] T013 Build mg_core_tests, mg_qt_tests, midigenesis_ws, midigenesis_studio_core and run the feature tests plus `core.r6_studio_envelope`, `core.r6_studio_exit_codes`, the studio/CLI suites touched and `governance.(interface_index|r6_test_honesty)`; planted fault (read to end of input) makes the acceptance test fail

## Dependencies

T001 -> T002 -> T003/T004 -> US1 (T005-T007) and US2 (T008-T010) -> Polish. US1 and US2 share the helper; T005/T006 and T008 touch the same files, so they run in sequence.

## Parallel examples

- T005 (ws_cli.cpp) and T006 (studio_core.cpp) [different files] once T003 is done.
- T010 (core check) and T007 (Qt acceptance) once both call sites use the helper.

## Implementation strategy

MVP = Phase 2 + US1 (the size bound and the acceptance test); then US2 (time bound) and polish.
