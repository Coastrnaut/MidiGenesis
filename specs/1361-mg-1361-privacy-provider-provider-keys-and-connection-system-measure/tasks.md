# Tasks: MG-1361 Catch brief connections, fit the timeout to the output limit, probe support after approval

**Input**: Design documents from `specs/1361-mg-1361-privacy-provider-provider-keys-and-connection-system-measure/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/measure.md, quickstart.md

**Split**: Part A = US1 (MG-1361), Part B = US2 (MG-1361a), Part C = US3 (MG-1361b, window tasks MG-1361b-gui). Each part is
gated alone; files are disjoint.

**Tests**: loopback helpers and scripted servers only; zero outbound connections; no spend; stand-ins never count.

**CTest regex** (targeted, after the final `git merge main`):
- A: `^(backlog\.cap_0075\.ac01_detect_brief_outbound_connection|governance\.offline_probe_(selftest|negative))$`
- B: `^(backlog\.cap_0075\.ac02_fit_request_timeout_output_limit|core\.model_parameters|core\.claude_connect|governance\.interface_index)$`
- C: `^(backlog\.cap_0075\.ac03_probe_provider_structured_output_too|test_ai_connection_e2e|core\.r6_audit_fields|governance\.interface_index)$`

**Planted faults**:
- **A1** the observer sampling once per second (`kSamplePeriodS = 1.0`): the 20 ms helper is missed and the test fails.
- **A2** a gap over 10 ms reported clean: the coarse-observer case must give `observer_too_coarse`.
- **B1** a fixed 60 s Claude timeout: the 32,000-token case must give more than 120 s.
- **B2** an override replaced by the derived value: the override case must keep its value.
- **B3** the chain built with the stored 60 s default instead of the fitted value.
- **C1** the check sent before approval: the recording server must count 0 requests before `accept`.
- **C2** the check sent to a Claude target: 0 requests and result `declared`.
- **C3** the check resent after an unknown result: exactly 1 request.
- **C4** an old record without `capability_results` rewritten with a value: must read back unchanged.

## Phase 1: Setup

- [ ] T001 Read `watch` (~lines 260-360) and `selftest` (line 729) in tools/repo_check/checks/offline_probe.cpp and
  `childSeeded` in tools/repo_check/checks/offline_probe_os_windows.cpp / offline_probe_os_posix.cpp

## Phase 2: Foundational

- [ ] T002 No shared foundation (parts are independent); confirm each part's files in plan.md Project Structure before starting

## Phase 3: User Story 1 - A brief connection is caught (P1, Part A, MG-1361)

- [ ] T003 [US1] Add `childBrief(int ms)` (own loopback listener, one connection held `ms` ms, closed, then 300 ms sleep)
  to tools/repo_check/checks/offline_probe_os.h, offline_probe_os_windows.cpp and offline_probe_os_posix.cpp; dispatch
  `child brief MS` in tools/repo_check/checks/offline_probe.cpp (~line 775)
- [ ] T004 [US1] Record `max_gap_ms` (largest time between two completed samples) in the watch loop and report it; a run
  with no violation and `max_gap_ms > 10` gets verdict `observer_too_coarse`, exit 2, in tools/repo_check/checks/offline_probe.cpp
- [ ] T005 [US1] Add the brief-20 case to `selftest` (must be flagged, like `seeded`) and a new mode `selftest-brief N`
  printing `offline_probe brief: K/N caught` (exit 0 only when K == N) in tools/repo_check/checks/offline_probe.cpp;
  update the usage text and header comment (the "can be missed" limit now states the 10 ms bound)
- [ ] T006 [US1] Register `backlog.cap_0075.ac01_detect_brief_outbound_connection` (`mg_add_repo_check ... ARGS
  selftest-brief 20`, PASS_REGULAR_EXPRESSION "offline_probe brief: 20/20 caught", TIMEOUT 300, RUN_SERIAL because it
  samples machine-wide tables) in tests/repo_check/batches/r6-282.cmake
- [ ] T007 [US1] Add the coarse-observer case (A2) to tests/repo_check/r6-282/offline_probe_driver.cmake through a test-only
  `--sample-period-ms 50` option of `watch` (documented as a test option), expecting exit 2 and `observer_too_coarse`

## Phase 4: User Story 2 - The timeout fits the output limit (P1, Part B, MG-1361a)

- [ ] T008 [P] [US2] Add `kClaudeTimeoutBaseSeconds = 60`, `kClaudeTimeoutTokensPerSecond = 30`,
  `kClaudeMaxDerivedTimeoutSeconds = 600` to include/midigenesis/ai/model_parameters.h
- [ ] T009 [US2] In src/ai/provider/model_parameters.cpp (~line 250) derive Claude `timeoutSeconds = clamp(60 +
  requestOutputTokens / 30, 120, 600)`, source Default, note "60 s plus the output limit at an assumed 30 tokens per
  second (120 to 600 s)"; keep the Override branch (~line 287) unchanged
- [ ] T010 [US2] Test `backlog.cap_0075.ac02_fit_request_timeout_output_limit`: add mode `fitted_timeout` to
  tests/core/model_parameters_check.cpp (output 1024 -> 120 s; 32,000 -> 600 s bound check > 120; override 90 kept;
  local unchanged 300..900) and register it in tests/core/CMakeLists.txt beside `core.model_parameters` (faults B1, B2)
- [ ] T011 [US2] Add to the same backlog test a Qt-free check that the parameters applied to settings give
  `limits.timeoutSeconds` equal to the fitted value, and a Qt test case in tests/qt/ (existing provider-parameter test
  program, if present, else `mg_add_backlog_qtest`) that the Claude config built by src/qt/providersettings.cpp:284 has
  `timeoutMs == fitted * 1000` (fault B3); no request is sent

## Phase 5: User Story 3 - Capability check after approval (P2, Part C, MG-1361b)

- [ ] T012 [US3] Add include/midigenesis/qt/capability_check.h and src/qt/capability_check.cpp (Qt support library) with
  `checkLocalCapabilities(config, policy, consentRecorded, listedToolUse, cancel)`: refuse `capability.not_approved` with
  0 requests unless `policy.mayContact(target, consentRecorded)`; return `declared` for remote kinds; one request (schema
  `{ok: boolean}`, tool `noop` unless `listedToolUse` is known, maxTokens 16); results "supported" | "rejected" |
  "unknown" per data-model; never resent
- [ ] T013 [US3] Extend the audit/run record: `capability_probe` "probed" and `capability_results` {schema, tools} only
  when a check ran, in include/midigenesis/ai/audit.h and src/ai/consent/audit.cpp (old records read unchanged)
- [ ] T014 [US3] Test `backlog.cap_0075.ac03_probe_provider_structured_output_too` in tests/qt/cap_0075_capability_check.cpp
  (`mg_add_backlog_qtest` in tests/qt/CMakeLists.txt): a recording loopback server; cases supported, schema rejected
  (HTTP 400 naming response_format), tools rejected, timeout -> unknown, before approval (C1), Claude target (C2), one
  request only (C3), old record (C4)
- [ ] T015 [US3] (MG-1361b-gui) In src/gui/ai_connection.cpp `useLocal` (~line 633) run the check after
  `policy_->accept(t)` and before `finish(o)` on a worker; a rejected capability sets the matching
  `LocalModelSettings::supportsStructuredOutput` / `supportsTools` false for this connection; say the result in the
  connected status line
- [ ] T016 [US3] (MG-1361b-gui) Extend `localJourney` in tests/gui/test_ai_connection_e2e.cpp: the loopback stand-in
  records the check request before the plan request and none before acceptance

## Phase 6: Polish

- [ ] T017 Regenerate the interface index for model_parameters.h, audit.h and the new capability_check.h
  (tests/resources/generated/reference/interfaces/interface-index.json)
- [ ] T018 Run each part's regex through the test token after the final `git merge main`; report per test

## Dependencies

- Parts A, B, C are independent; within C, T012 -> T013 -> T014 -> T015 -> T016.
- T017 after B and C; T018 last per part.

## Parallel examples

- A (T003-T007), B (T008-T011) and C (T012-T014) can run in three slots at once (disjoint files).

## Implementation strategy

Gate A and B first (small, P1); C after, with its window tasks as MG-1361b-gui.
