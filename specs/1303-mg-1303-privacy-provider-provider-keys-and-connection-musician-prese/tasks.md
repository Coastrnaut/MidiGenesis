# Tasks: Clear key problems, error remedies and a setup summary before connecting (MG-1303)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/presentation-and-setup.md

**Test regex (targeted run)**: `^(backlog\.cap_0017\.ac0[1-3]_.*|test_claude_cli_studio_route|test_claude_cli_live_guard|test_cli_send_preview|test_proof_d_cases|test_claude_cli_usage_reader|backlog\.cap_0014\..*|governance\.(interface_index|r6_test_honesty))$`

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1303-mg-1303-privacy-provider-provider-keys-and-connection-musician-prese/RESUME.md

## Phase 2: Foundational

- [ ] T002 Create tests/core_standalone/connect_presentation_check.cpp (modes `ac01`, `ac02`, prints "connect_presentation_check: OK <mode>") and register `backlog.cap_0017.ac01_show_key_without_model_access_key_pr` and `backlog.cap_0017.ac02_show_remedy_provider_error_type` (`mg_core_tests connect_presentation_check ac01|ac02`, PASS_REGULAR_EXPRESSION, TIMEOUT 300) in a new MG-1303 block of tests/privacy_provider.cmake

## Phase 3: User Story 1 - a key without model access is a key problem (P1)

**Independent test**: `backlog.cap_0017.ac01_show_key_without_model_access_key_pr`

- [ ] T003 [US1] Add `enum class ConnectProblem { None, Key, KeyCustody, Connection, Cancelled }`, `connectProblemName` ("none | key | key_custody | connection | cancelled"), `struct ConnectPresentation { ConnectProblem problem; bool keepDialogOpen; std::optional<ProviderFailure> statusFailure; std::string message; }` and `connectPresentation(const ConnectError&)` to include/midigenesis/ai/claude_connect.h and src/ai/provider/claude_connect.cpp, following the contract table exactly (Key: KeyFormat, ConsentMissing, InvalidKey, NoAccess, NoModels, NoOpus, PinnedUnavailable; KeyCustody: StoreFailed; Connection: Network, RateLimited, ProviderError, Malformed with `statusFailure` = kind and HTTP status only; Cancelled and None: no statusFailure)
- [ ] T004 [US1] Mode `ac01` in tests/core_standalone/connect_presentation_check.cpp: planted `ProviderFailure` 403 and an empty model page through `classifyModelsFailure`/`validate` with a MOCK `ClaudeModelsPort` → NoAccess / NoModels → problem key, `keepDialogOpen`, no `statusFailure`; a `ConnectionStatusMachine` fed only `statusFailure` makes 0 announcements; Network and ProviderError give one; every `ConnectErrorKind` maps to one class; plant (a presentation that announces for no-access) makes the mode fail

## Phase 4: User Story 2 - each provider error shows its own remedy (P1)

**Independent test**: `backlog.cap_0017.ac02_show_remedy_provider_error_type`

- [ ] T005 [US2] Add `enum class RemedyKind { Billing, Overload, RateLimit, Key, Permission, Network, Timeout, Request, Other }`, `remedyKindName`, `struct ProviderErrorNotice { std::string title; RemedyKind remedyKind; std::string remedy; int httpStatus; }` and `providerErrorNotice(const ProviderFailure&)` to include/midigenesis/ai/resilience.h and src/ai/provider/resilience.cpp with the contract's kind mapping and the plan's billing and overload texts; other kinds reuse `adviseFailure(f)`; `adviseFailure` unchanged
- [ ] T006 [US2] Mode `ac02` in tests/core_standalone/connect_presentation_check.cpp: `makeFailure` with `failureKindForHttpStatus(402)` → billing remedy (mentions billing and that nothing is resent); 529 → overload remedy; every `FailureKind` gives a non-empty remedy; a stream `billing_error` gives billing; a failure message holding a planted fake key and prompt never appears in title or remedy; plant (one generic remedy for 402 and 529) makes the mode fail

## Phase 5: User Story 3 - setup summary before turning on Claude Code (P2)

**Independent test**: `backlog.cap_0017.ac03_show_target_workspace_command_before`

- [ ] T007 [US3] Add `struct CliSetupSummary`, `setupSummary() const` and `confirmSetup(const std::string& sha256)` to include/midigenesis/qt/cli_studio_route.h and src/qt/cli_studio_route.cpp: work folder = `program()->workRoot`, else `QDir::tempPath()` (as src/qt/claude_cli.cpp:175); args = `buildCliArgs` for the route's model and effort with system text `<system text>`, plus `<prompt>` for standard input; canonical text one item per line; `sha256` of it; program not found → `programFound` false and confirm refused
- [ ] T008 [US3] Gate `CliStudioRoute::choose(true)` (src/qt/cli_studio_route.cpp:160) on a saved confirmation equal to the current summary (`cli.route.setup_not_shown`, state unchanged); save optional `setup_confirmed {sha256, at}` with the route settings ("written only when set"), log "<time> setup summary <sha256> confirmed by the person"; `choose(false)` and a stored `chosen: true` without the field stay as today
- [ ] T009 [US3] Write tests/qt/cli_setup_summary_check.cpp with the fake program of tests/qt/claude_cli_test_util.h (never started): summary lists folder, program, version and args with both placeholders and no variable values; `choose(true)` refused before confirmation; `confirmSetup(sha)` then `choose(true)` succeeds and logs; changing the work root or model makes the old confirmation stale (refused); a planted settings file with `chosen: true` and no confirmation loads as on; program not found refuses; plant (choose without the summary step) makes the test fail
- [ ] T010 [US3] Register `backlog.cap_0017.ac03_show_target_workspace_command_before` with `mg_add_backlog_qtest(... cli_setup_summary_check qt/cli_setup_summary_check.cpp)` and `target_link_libraries(cli_setup_summary_check PRIVATE mg_qtsupport)` in tests/qt/CMakeLists.txt
- [ ] T011 [US3] Insert `route.confirmSetup(route.setupSummary().sha256)` before every `choose(true)` in tests/qt/test_claude_cli_studio_route.cpp (:67, :133, :139), tests/qt/test_claude_cli_live_guard.cpp (:94), tests/gui/test_cli_send_preview.cpp (:56, :116, :142) and tests/gui/test_proof_d_cases.cpp (:92, :233, :294) and tests/qt/test_claude_cli_usage_reader.cpp (:44); search src/ and tests/ again for any other `choose(true)` caller first

## Phase 6: Polish

- [ ] T012 Add rows for the three new tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them (kept sorted); check test honesty for the PASS_REGULAR_EXPRESSION tests (tests/r6/end_user_paths/honesty-reasons.json if needed)
- [ ] T013 Build the touched targets through the build token and run the targeted regex; record results in RESUME.md
- [ ] T014 Note the GUI splits (connect dialog using `connectPresentation`, notice widget using `providerErrorNotice`, Claude Code panel showing `setupSummary` and calling `confirmSetup` in src/gui/cli_route_settings_panel.cpp) for the lead in RESUME.md

## Dependencies

- T002 before T004 and T006. T007 before T008; T008 before T009 and T011.
- US1, US2 and US3 are independent of each other.

## Parallel examples

- T003-T004 (claude_connect), T005-T006 (resilience) and T007-T011 (cli route) touch disjoint source files; T004 and T006
  share the test file, so do them in sequence.

## Implementation strategy

MVP: US1 and US2 (core rules, one test program). Then US3 with the caller updates in one commit so the suite stays green.
