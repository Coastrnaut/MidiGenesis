# Tasks: MG-1953 MCP and role tools, system: guard

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/guards.md](contracts/guards.md)
**Tests**: requested by the acceptance (named CTest tests with planted variants).

## Phase 1: Setup

- [ ] T001 Confirm the slot build is configured (build/windows-msvc-ninja) and RESUME.md is current in specs/1953-mg-1953-mcp-and-role-tools-system-guard/RESUME.md

## Phase 2: Foundational

- [ ] T002 Add `stopAfterTool` (predicate on call and outcome, evaluated after a turn's handlers) to ToolLoopOptions and `stoppedByTool` to ToolLoopResult in include/midigenesis/ai/toolloop.h; implement the stop (ok true, no further send) in src/ai/provider/toolloop.cpp

## Phase 3: User Story 1 - calls per turn (P1)

**Independent test**: backlog.cap_0404.ac01_calls_per_turn_option passes; _planted fails its oracle.

- [ ] T003 [US1] Add `maxCallsPerTurn` ("default 8; callsPerTurn() = clamp(1..8)") to RoleToolPolicy in include/midigenesis/orchestration/role_tool_session.h and src/orchestration/roles/role_tool_session.cpp
- [ ] T004 [US1] Pass the setting to `opts.maxToolCallsPerTurn` and record Provenance `calls_per_turn` only when != 8 in src/orchestration/roles/role.cpp (and the Provenance header)
- [ ] T005 [US1] Name the setting in the coordinator's "tool loop offered" log line when != 8 in src/orchestration/coordinator.cpp
- [ ] T006 [US1] Check program modes `calls-per-turn` / `calls-per-turn-planted` in tests/core_standalone/system_guard_check.cpp (option 1: two-call turn refused tool.too_many_calls, 0 tools run, record names 1; option 1 single call ok; default: two calls run, record without calls_per_turn; 0 and 99 held to 1 and 8)

## Phase 4: User Story 2 - closed stdout (P1)

**Independent test**: mcp.exit_on_closed_stdout passes; the stand-in in mode closed-stdout-hang is caught.

- [ ] T007 [US2] Ignore SIGPIPE on POSIX in src/mcp/main.cpp
- [ ] T008 [P] [US2] Add `RunSpec::closeStdout` (parent closes the read end at start) in tests/harness/subprocess.h and tests/harness/subprocess.cpp
- [ ] T009 [P] [US2] Add mode `closed-stdout-hang` (keeps running 25 s after a failed write) to tests/scripts/standins/mcp_buffering_standin.cpp
- [ ] T010 [US2] Process check tests/scripts/mcp_closed_stdout_check.cpp (closes output, sends initialize with input open, requires exit 0 within 15 s)

## Phase 5: User Story 3 - plan loop (P1)

**Independent test**: ai.plan_loop_stops_on_valid passes; _planted fails.

- [ ] T011 [US3] Plan loop include/midigenesis/orchestration/plan_tool_loop.h and src/orchestration/plan_tool_loop.cpp: one strict client tool `plan_check` (input `{"source": string}`, length 1..262144 checked by the handler), messages `line <n>: <rule>: <message>`, stop after the valid turn
- [ ] T012 [US3] Check program modes `plan-loop` / `plan-loop-planted` in tests/core_standalone/system_guard_check.cpp (invalid then valid with a third answer ready: 2 requests, ok, plan returned, every message has line and rule; never-valid script ends at the bound with ok false)

## Phase 6: Polish

- [ ] T013 Register the 5 tests in tests/mcp/CMakeLists.txt (programs in mg_core_tests), add core-step rows if dropped in tests/governance/gate_core_step/core-step-dropped-tests.tsv, honesty entries in tests/r6/end_user_paths/honesty-reasons.json if required
- [ ] T014 Build mg_core_tests and midigenesis_mcp, run the feature tests plus `^mcp\.` and `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T002 before T011; T003 before T004..T006; T008 and T009 before T010; T013 after T006, T010, T012; T014 last.
Parallel: T008/T009; US2 is independent of US1 and US3.

## Strategy

US1 first (smallest), then US2, then US3; one commit per story.
