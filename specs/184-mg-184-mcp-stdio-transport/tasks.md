# Tasks: MG-184 MCP stdio transport

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/server.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Add `add_executable(midigenesis_mcp mcp/main.cpp)` linking `mg_mcp` only (architecture check that it links nothing else) in src/CMakeLists.txt; register CTests `mcp.stdio_legacy`, `mcp.stdio_modern`, `mcp.stdio_noise` (CMake script, MIN_STDERR_LINES 3, `--verbose`, EXPECT_LINES 8 / 7 / 11, MAKE_OVERSIZED for noise) and `mcp.stdio_usage` (unknown flag → WILL_FAIL) in tests/CMakeLists.txt (FR-001, FR-008)

## Phase 2: Foundational

- [X] T002 Declare `McpServer`, `ServerOptions` (toolBudget 10000 ms), `LogLevel`, `serverVersion`, `kServerName` "midigenesis" in include/midigenesis/mcp/server.h with a stub src/mcp/server.cpp and a stdio loop src/mcp/main.cpp (FR-001..FR-007)
- [X] T003 Write tests/cmake/mcp_stdio_test.cmake (exit 0 within 60 s; every stdout line one JSON object with `jsonrpc` "2.0", exactly one of result/error, no `method`; response count; stderr line minimum; golden comparison with `@VERSION@`) (FR-004, FR-005, FR-008)
- [X] T004 Write interop inputs tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28,noise}.in.jsonl from the official example shapes (initialize, initialized, ping, tools/list, tools/call ok/invalid/unknown, cancelled notification, unsupported method, second initialize; discover, list, call with trace context, unsupported revision, missing capabilities, missing metadata, ping; garbage, blank, truncated JSON, batch, null id, wrong jsonrpc, client response, invalid notification, escape sequences in arguments, non-object params) (FR-002, FR-003, FR-006)
- [X] T005 Write failing in-process tests tests/unit/test_mcp_server.cpp (legacy handshake and tools, legacy negotiation, modern stateless requests, modern version errors, requests without metadata, protocol errors incl. >1 MiB and CRLF, tool errors, notifications never answered, logs only through the sink) and an MG-184 step in tests/core_standalone/mcp_check.cpp; record the red log in .autonomy/evidence/MG-184/red-phase-build.log (FR-002..FR-006, FR-009)

## Phase 3: User Story 1 - Launchable local server (P1)

- [X] T006 [US1] Implement src/mcp/server.cpp: dual-era dispatch (initialize/legacy state, modern `_meta`, ping, server/discover, tools/list single page, tools/call with budget), modern `resultType` + serverInfo `_meta`, legacy shapes (FR-002, FR-003, FR-009)
- [X] T007 [US1] Implement src/mcp/main.cpp: options (`--verbose`, `--quiet`, `--root`, `--version`, `--help`, unknown → exit 2), binary stdin/stdout, bounded chunked line reader, exit 0 at EOF or closed stdout (FR-001, FR-007)

## Phase 4: User Story 2 - Stdout purity (P1)

- [X] T008 [US2] Generate the golden outputs tests/fixtures/mcp/interop/*.expected.jsonl from the built executable, review every line against docs/mcp/protocol.md (ids, codes, shapes, no logs) and replace the version with `@VERSION@` (FR-004, FR-008)
- [X] T009 [US2] Route every diagnostic through the log sink to stderr (`midigenesis_mcp <level>: …`), oversized lines answered with -32700 and recovery on the next line (FR-005, FR-006)

## Phase 5: User Story 3 - Safe tool failures (P2)

- [X] T010 [US3] Map unknown tool / bad name / non-object arguments to -32602 and argument, handler and budget failures to `isError` results without `structuredContent` in src/mcp/server.cpp (FR-003)

## Phase 6: Polish

- [X] T011 [P] Update docs/mcp/protocol.md: compatibility matrix rows with process-level evidence (`mcp.stdio_*`), "Running the server" section (flags, logs, exit codes) (SC-004)
- [X] T012 [P] Add an implemented mitigation to threat T05 in docs/security/threat-register.json (bounded 1 MiB lines, refused batches/malformed input, server keeps serving) citing `test_mcp_server::protocolErrors` and `mcp.stdio_noise`; regenerate docs/security/threat-model.md; keep `python -I scripts/threat_check.py` clean (FR-006)
- [X] T013 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-184/ (SC-004)

## Dependencies

T001 → T002 → T003/T004 → T005 (red) → T006 → T007 → T009 → T010 → T008 (goldens after behaviour is final) → T011/T012 → T013.

## Parallel Examples

T003 and T004 in parallel; T011 and T012 in parallel.

## Implementation Strategy

MVP = US1 + US2 (interop fixtures and stdout purity are the acceptance); US3 hardens tool errors.

## Phase 7: Convergence

- [X] T014 Route the executable's own startup/shutdown log lines in src/mcp/main.cpp through the selected log level so `--quiet` prints errors only per FR-005 (partial)
- [X] T015 Assert that an unknown flag exits 2 with empty stdout (usage only on stderr) in tests/cmake/mcp_stdio_test.cmake / tests/CMakeLists.txt (`mcp.stdio_usage`) per Spec Edge Cases (partial)
