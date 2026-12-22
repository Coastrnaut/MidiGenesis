# Tasks: The offline probe flags any listener of the MCP server, loopback included (MG-3079)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [contracts/offline-probe-listeners.md](contracts/offline-probe-listeners.md)

## Phase 1: Setup

- [x] T001 Write RESUME.md in specs/3079-mg-3079-additions-mg-184-eng/ (state, next step), removed in the id's last commit

## Phase 2: Foundational

- [x] T002 Add pure `isListener(proto, state)` (state "LISTEN" or proto starting "udp") and `isViolation(cls, listener, allowLoopback, denyListeners)` in tools/repo_check/checks/offline_probe.cpp; use it in `watch()`, which gains a `denyListeners` parameter (default false) and sets report key `deny_listeners` only when true

## Phase 3: User Story 1 - A listener in the MCP server fails a test (P1)

**Independent test**: `backlog.r_idea_23204.ac01` prints `mcp listeners: NONE (4 cases)`.

- [x] T003 [US1] Turn the rule on for the `mcp.end_to_end` step of `smoke()` in tools/repo_check/checks/offline_probe.cpp
- [x] T004 [US1] Add helper `child connect PORT` (one loopback client connection via `connectOnce`) in tools/repo_check/checks/offline_probe.cpp
- [x] T005 [US1] Add mode `mcp-listeners --core-tests EXE --mcp EXE [--timeout S]` with cases exchange, planted (`child seeded` under the rule must have a listener violation), contrast (same child without the rule clean), client (`child connect` to a probe-owned sink, clean under the rule) in tools/repo_check/checks/offline_probe.cpp
- [x] T006 [US1] Register `backlog.r_idea_23204.ac01` (WIN32 AND TARGET midigenesis_mcp, PASS `mcp listeners: NONE`) in tests/repo_check/batches/r6-282.cmake; list it under check offline-probe in tests/repo_check/parity/r6-282.json; add a core-step-dropped row in tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it

## Phase 4: User Story 2 - The rule for every probe run (P2)

- [x] T007 [US2] Add `--deny-listeners` to the `watch` command line and the usage/header comment in tools/repo_check/checks/offline_probe.cpp
- [x] T008 [US2] Add planted cases `listener-rule/*` to `selfTest()` (TCP LISTEN loopback flagged only with the rule; UDP loopback flagged only with the rule; loopback client never flagged with loopback allowed; external connection always flagged) in tools/repo_check/checks/offline_probe.cpp

## Phase 5: Polish

- [x] T009 Build mg_repo_check, mg_core_tests, midigenesis_mcp through the token; run `^(backlog\.r_idea_23204\.ac01|governance\.offline_probe_(selftest|negative)|release\.offline_smoke|governance\.r6_repo_check_batch_parity)$`
- [x] T010 Planted fault: make `isViolation` ignore `denyListeners`, rebuild, confirm ac01 fails at the planted case, revert
- [x] T011 Remove RESUME.md and commit

## Dependencies

T002 before T003-T008; T009 after all code tasks; T010 after T009. US2 is independent of US1 after T002.
