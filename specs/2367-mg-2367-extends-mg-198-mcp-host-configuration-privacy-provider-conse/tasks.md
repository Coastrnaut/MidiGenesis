# Tasks: MG-2367 MCP connection readiness steps (extends MG-198)

**Input**: design documents in `specs/2367-mg-2367-extends-mg-198-mcp-host-configuration-privacy-provider-conse/`
**Tests**: requested (FR-009, CTest `backlog.r8_094.ac01`).

## Phase 1: Setup

- [ ] T001 Confirm the MG-198 baseline: read include/midigenesis/mcp/host_config.h and src/mcp/host_config.cpp; note the last line of the current text (tool-name list) so the section is appended after it

## Phase 2: Foundational

- [ ] T002 Declare `struct ReadinessStep { int number; std::string name; std::string state; std::string action; }`, `std::vector<ReadinessStep> connectionReadiness(const HostConfigRequest&)` and `std::string renderReadiness(const std::vector<ReadinessStep>&)` in include/midigenesis/mcp/host_config.h (state is one of `ready`, `action needed`, `to do by you`, `not observed`)

## Phase 3: User Story 1 - readiness section (P1) MVP

**Independent test**: `backlog.r8_094.ac01` prints `mg2367_readiness_check: OK` and both planted faults `caught`.

- [ ] T003 [US1] Write the test tests/mcp/mg2367_readiness_check.cpp first: oracle `readinessOk(text, buildTree)` checks the heading, 4 numbered steps in order with the contract's names, the install state (`action needed` iff build tree, else `ready`), steps 2-3 `to do by you`, step 4 `not observed` and never `ready`; runs renderHostConfig on 3 build-tree paths (`C:\w\build\R\m.exe`, `D:\x\out\m.exe`, `C:\s\cmake-build-release\m.exe`) and 2 installed paths for every host kind; checks the text before the section equals a reference rendering without it (byte-identity) and a refused request still errors; planted faults: (a) MG-198 output with the section cut off, (b) section with step 1 `ready` for a build-tree path; both must be rejected
- [ ] T004 [US1] Register `backlog.r8_094.ac01` (program `mg2367_readiness_check` on mg_core_tests, links mg_mcp, PASS_REGULAR_EXPRESSION `mg2367_readiness_check: OK`) in tests/privacy_provider_r7.cmake
- [ ] T005 [US1] Implement connectionReadiness and renderReadiness in src/mcp/host_config.cpp per contracts/readiness-section.md (host actions for claude-code, mcp-json, claude-desktop and all; install action names docs/mcp/README.md)
- [ ] T006 [US1] Append `"\n" + renderReadiness(connectionReadiness(request))` at the end of renderHostConfig in src/mcp/host_config.cpp; leave warnings and refusals unchanged
- [ ] T007 [US1] Build mg_core_tests and midigenesis_mcp through the build token; run `backlog.r8_094.ac01` and the MG-198 tests (`mcp.print_config*`, the host config unit tests) through the test token

## Phase 4: User Story 2 - documented install step (P2)

- [ ] T008 [US2] Add a "Connection readiness" paragraph to the host configuration part of docs/mcp/README.md: the four steps, the states, that the handshake is never marked ready, and that installing a copy outside the build tree is a user step that no test runs

## Phase 5: Polish

- [ ] T009 Regenerate the interface index only if a new schema literal, CLI command or MCP tool was added (none expected: no new flag); run `governance.interface_index` and `governance.r6_test_honesty`
- [ ] T010 Remove RESUME.md in the last commit of MG-2367

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007; T008 is independent of T003-T007 ([P] with them); T009-T010 last.

## Implementation strategy

MVP is US1 (T001-T007). US2 is one documentation paragraph.
