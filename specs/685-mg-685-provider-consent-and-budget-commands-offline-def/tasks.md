# Tasks: Provider, consent and budget commands (MG-685, R6-063)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/studio-provider.md, quickstart.md
**Tests**: required (test-first); the five named tests are written before the code they guard.

## Phase 1: Setup

- [x] T001 Create tests/cli/studio/provider/ with fixtures ok, timeout, refusal, malformed and uncertain `*.mock.json` (`mg.mock_script` v1: `{"format":"mg.mock_script","version":1,"replies":<mg.authored_replies v1>,"faults"?:<mg.fault_schedule v1>}`; replies are JSON-object texts) in tests/cli/studio/provider/fixtures/
- [x] T002 Register the five named tests in tests/cli/studio/provider/provider.cmake (included from tests/CMakeLists.txt): core.* on the mg_core_tests runner linking mg_studio_cli; cli.* need midigenesis_ws and mg_repo_check, with the Qt bin folder on PATH

## Phase 2: Foundational

- [x] T003 Hooks in src/cli/studio_core.h and src/cli/studio_core.cpp: `addProviderCommands` declaration; `Invocation::ids` and `Invocation::now`; `i-agree` flag; MG-685 option block (provider, scope, session, prompt, model as strings; max-tokens, max-requests, max-input-tokens, max-output-tokens as integers when all digits; max-cost-usd as a number); `studio.provider.unavailable_in_cli` -> 7 in exitCodeFor and studioErrorCodes
- [x] T004 Move `readAuditFile` out of the anonymous namespace in src/cli/studio_audit.cpp and declare it in src/cli/studio_audit_file.h
- [x] T005 src/cli/studio_provider.h: `providerRequest(prompt, model, maxTokens)` (model default `studio-cli`, max_tokens default 256, range 1..4096) and the dispatch declarations; one call `addProviderCommands(r)` in src/cli/studio_commands.cpp

## Phase 3: User Story 1 - Offline default, mock and replay selectable and labelled (P1)

**Independent test**: core.r6_studio_provider_select, cli.r6_studio_provider

- [x] T006 [US1] Write core.r6_studio_provider_select (mode `select`) in tests/cli/studio/provider/studio_provider_check.cpp: list/show/select, offline default send (outcome offline, sent false, 0 calls), mock and replay labels (`provider_class`, is_mock true, live false, cost_usd 0, never the other label), replay recorded from providerRequest, replay divergence exit 10, claude/local exit 7, missing file 3, bad file 4
- [x] T007 [US1] Implement provider resolution (offline | mock: | replay: | refused classes), `provider list`, `provider show`, `provider select` with catalog records in src/cli/studio_provider.cpp
- [x] T008 [US1] Implement `provider send` with dispatch pipeline and manifest (`mg.studio.provider_run` v1, fields of data-model.md) in src/cli/studio_provider.cpp

## Phase 4: User Story 2 - Consent recorded only by the flag (P1)

**Independent test**: core.r6_studio_consent_flag

- [x] T009 [US2] Write core.r6_studio_consent_flag (mode `consent_flag`) in tests/cli/studio/provider/studio_provider_check.cpp: no flag -> 2 and no record; flag -> record (scope, flag `--i-agree`, actor `cli`, recorded_at); unknown scope 2; local/cloud 7; send without consent -> 8 with 0 calls and 0 attempts; consent per scope
- [x] T010 [US2] Implement `consent show` and `consent record` (workspace preference rows, scope `studio.consent`) and the consent gate in src/cli/studio_provider.cpp

## Phase 5: User Story 3 - Budget state and refusal before dispatch (P1)

**Independent test**: core.r6_studio_no_fallback (budget part), cli.r6_studio_provider

- [x] T011 [US3] Add budget cases to mode `no_fallback` in tests/cli/studio/provider/studio_provider_check.cpp: no session -> 9 (`studio.budget.no_session`); `--max-requests 1` then second send -> 9 (`studio.budget.exhausted`) with 0 further calls; `budget check` admitted/refused exit 0 writing nothing; `budget set` twice -> 7; `budget show` 0 USD and terminal states
- [x] T012 [US3] Implement `budget set`, `budget check`, `budget show` and the reservation/settle steps in src/cli/studio_provider.cpp

## Phase 6: User Story 4 - Failures without fallback or resend (P1)

**Independent test**: core.r6_studio_no_fallback, cli.r6_studio_provider_state_census

- [x] T013 [US4] Add failure cases to mode `no_fallback`: timeout, refusal, malformed reply, uncertain delivery, rate limit each exit 10 with `studio.provider.<failure>`, provider_calls 1, resent/switched/fallback false, attempt state and delivery as in spec US4; dry run outcome `would_send` with 0 calls
- [x] T014 [US4] Implement failure classification and terminal-state reporting in src/cli/studio_provider.cpp
- [x] T015 [US4] Write tests/cli/studio/provider/provider_cli_check.cpp mode `cli` (cli.r6_studio_provider: the quickstart sequence through midigenesis_ws on a temporary project, manifests checked, transcript written) and mode `census` (cli.r6_studio_provider_state_census: every catalog command with side effect `provider` x every state case under `mg_repo_check offline-probe watch --allow-loopback --expect-exit N`; asserts 0 violations, 0 switches/fallbacks/resends, 0 consent records without the flag)

## Phase 7: Polish

- [x] T016 [P] Write docs/cli/provider-state.md; add the commands and the exit-table row to docs/cli/README.md and docs/lab/reference/cli/studio-cli.md; regenerate docs/lab/reference/cli/command-catalog.md (`r6_studio_catalog_check docs ... --write`)
- [x] T017 Test-count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_studio_provider_select|core\.r6_studio_consent_flag|core\.r6_studio_no_fallback|cli\.r6_studio_provider|cli\.r6_studio_provider_state_census)"` lists 5
- [x] T018 Run the five named tests, then the full Release ctest (agent-ninja-release, through the build token); the core-release build and tests are the gate's (B6)
- [x] T019 Write evidence under .autonomy/evidence/MG-685/ (command, exit code, log sha256, revision; cli transcript)
- [x] T020 Checklist count 0 (`grep -c "\- \[ \]" specs/685-*/checklists/*.md`), merge main, final report

## Dependencies

Phase 1 -> Phase 2 -> US1 (resolution and send) -> US2, US3 (gates inside send) -> US4 -> Polish. Tests T006, T009,
T011, T013, T015 are written before their implementation tasks. All implementation tasks touch one file
(src/cli/studio_provider.cpp), so no [P] inside the stories; T016 is parallel to T017-T019.

## Implementation strategy

MVP = US1 (offline default and labelled mock/replay). Then the consent and budget gates, then failure handling and the
census. Commit after each phase.
