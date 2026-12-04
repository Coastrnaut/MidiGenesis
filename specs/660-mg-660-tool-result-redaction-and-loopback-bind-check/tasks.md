# Tasks: Tool-result redaction and loopback-bind check (MG-660, R6-047)

**Input**: Design documents from `specs/660-mg-660-tool-result-redaction-and-loopback-bind-check/`
(plan.md, spec.md, research.md, data-model.md, contracts/bind-and-relay.md, quickstart.md)

**Tests**: required (test-first). Named tests: `core.r6_tool_result_redaction`, `core.r6_loopback_bind_check`. Each
acceptance scenario has a check in the named test that fails before the implementation it guards.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Register both test programs in tests/core/CMakeLists.txt (`mg_test_program(mg_core_tests r6_tool_result_redaction_check core_standalone/r6_tool_result_redaction_check.cpp)` and `r6_loopback_bind_check`, PASS_REGULAR_EXPRESSION `<name>_check: OK`, linked to mg_core only), then re-run `cmake --preset windows-msvc`

## Phase 2: Foundational

- [X] T002 Declare the new API (no bodies yet beyond stubs that return empty/unchanged) in include/midigenesis/ai/connection_status.h (`AddressClass`, `BindObservation`, `ConnectionWarning`, `classifyAddress`, `localBindWarnings`, `auditHosts`, `relayHostSuffixes`) and include/midigenesis/ai/consent_policy.h (overload `consentRequired(kind, remote, policy, const BindObservation&, action)`), with stubs in src/ai/connection_status.cpp and src/ai/consent_policy.cpp so the red tests compile

## Phase 3: User Story 1 - Tool results never carry secrets to a model (P1)

**Goal**: planted secrets in tool answers and tool-call inputs never reach the payload.
**Independent test**: `core.r6_tool_result_redaction` (recording provider behind `PrivacyFilteredProvider`).

- [X] T003 [P] [US1] Write tests/core_standalone/r6_tool_result_redaction_check.cpp: US1-1 (sk-ant key, bearer token, registered session secret, listed secret, e-mail, Windows path in JSON-escaped form, Unix home path, personal term; report counts each category), US1-2 (JSON `api_key`, `access_token`, `password`, `secret`, `authorization` values -> `"[secret]"`, JSON still parses, keys kept; bare `token` unchanged), US1-3 (`sk-proj-`, `ghp_`, `AKIA`, `xoxb-` keys), US1-4 (earlier assistant tool-call input string value redacted, keys/numbers/structure unchanged), US1-5 (over-cap answer and over-cap `isError` answer truncated with marker, report truncated), US1-6 (musical-only answer unchanged), and a final scan of the whole recorded payload for every planted value (SC-001, >= 15 values); only invented fake values
- [X] T004 [US1] Build and run the test before implementation; record the failing output as the red-phase log in .autonomy/evidence/MG-660/
- [X] T005 [US1] In src/ai/privacy.cpp `redactText` (inside `regexPasses`): JSON credential-field rule (field list verbatim from FR-002; bare `token` excluded) and the four third-party key formats of FR-003
- [X] T006 [US1] In src/ai/privacy.cpp `sanitizeRequest`: redact tool-call inputs of earlier assistant turns value by value (strings through `redactText`, values under credential keys -> `"[secret]"`, structure unchanged); update the header comment in include/midigenesis/ai/privacy.h
- [X] T007 [US1] Build and run `core.r6_tool_result_redaction` until it passes; run the existing privacy suites (`ctest -R "privacy|role_tool|ai\."` prefixes) to confirm they stay green

## Phase 4: User Story 2 - A "local" server reachable from other computers is never treated as local (P1)

**Goal**: bind check warns and consent is required for any non-loopback resolution or listening address.
**Independent test**: `core.r6_loopback_bind_check` (fixed observations, no network).

- [X] T008 [P] [US2] Write tests/core_standalone/r6_loopback_bind_check.cpp: address classification table (127.0.0.1, 127.5.6.7, ::1, [::1], ::ffff:127.0.0.1, 0.0.0.0, ::, 192.168.1.20, ::ffff:10.0.0.1, fe80::1%eth0, garbage -> classes per FR-008), US2-1 (`0.0.0.0` and `::` listen -> `ai.local.bind_all_interfaces`, consent required), US2-2 (`192.168.1.20` listen -> `ai.local.bind_non_loopback`), US2-3 (name resolving to non-loopback with remote=false -> `ai.local.resolves_non_loopback`, consent required), US2-4 (observation with host `localhost` and no resolved addresses -> `ai.local.bind_unknown`, consent required; proves the check never resolves names, FR-010), US2-5 (loopback-only -> 0 warnings, Exempt keeps no consent, Require keeps consent), US2-6 (Claude true, Offline/Mock false with any observation); every warning names its subject
- [X] T009 [US2] Build and run before implementation; append the failing output to the red-phase log
- [X] T010 [US2] Implement `classifyAddress` (IPv4 dotted quad, IPv6 with `::` compression, brackets and zone id stripped, IPv4-mapped) and `localBindWarnings` (rules 1-5 of data-model.md) in src/ai/connection_status.cpp
- [X] T011 [US2] Implement the consent overload in src/ai/consent_policy.cpp (LocalCompatible: `remote || loopback == Require || !localBindWarnings(obs).empty()`; other kinds delegate)

## Phase 5: User Story 3 - Relay endpoint audit (P2)

**Goal**: relay and tunnel hosts are flagged.
**Independent test**: `core.r6_loopback_bind_check` relay section.

- [X] T012 [US3] Add to tests/core_standalone/r6_loopback_bind_check.cpp: US3-1 (`abc123.ngrok-free.app`, `my-tunnel.trycloudflare.com`, `https://x.loca.lt:443/path` flagged with service named), US3-2 (`api.anthropic.com`, `127.0.0.1`, `localhost` not flagged), US3-3 (`notngrok.example.com`, `ngrok.io.example.com` not flagged), every suffix of the FR-009 list flagged once (SC-004); run red
- [X] T013 [US3] Implement `relayHostSuffixes` (FR-009 list verbatim) and `auditHosts` (normalise scheme/userinfo/path/port/brackets/trailing dot, lower case; whole-label suffix) in src/ai/connection_status.cpp; build and run `core.r6_loopback_bind_check` until it passes

## Phase 6: Polish & Cross-Cutting

- [X] T014 Merge main (`git merge main`, resolved and committed at once) before the final run
- [X] T015 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_tool_result_redaction|core\.r6_loopback_bind_check)"` prints `Total Tests: 2`
- [X] T016 Release build (below-normal, -j 8) and the named tests; then the FULL Release ctest (`ctest --preset windows-msvc-release -j 8`), rerunning load-related timeouts alone; core-release build/tests skipped in the slot (B6, gate covers)
- [X] T017 Write evidence under .autonomy/evidence/MG-660/<UTC>/ (commands, exit codes, log sha256, revision) in evidence.md
- [X] T018 Confirm `grep -c "\- \[ \]" specs/660-mg-660-tool-result-redaction-and-loopback-bind-check/checklists/*.md` prints 0 for every file; `git diff main --stat -- src/cli src/mcp src/studio*` is empty (FR-012: no exit code, CLI command or MCP tool added); slot clean; P9 report

## Dependencies & Execution Order

- T001 -> T002 -> (US1: T003 -> T004 -> T005 -> T006 -> T007) and (US2: T008 -> T009 -> T010 -> T011) -> US3 (T012 -> T013) -> T014..T018.
- US1 and US2 are independent (disjoint source files: privacy.cpp vs connection_status.cpp/consent_policy.cpp); US3 shares
  the bind test file and connection_status.cpp with US2, so it follows US2.

## Parallel Examples

- T003 and T008 [P]: two different test files.

## Implementation Strategy

MVP = US1 (the C10-R2 behaviour). Then US2 (consent no longer trusts the profile flag), then US3 (audit aid). One WIP
commit per phase.
