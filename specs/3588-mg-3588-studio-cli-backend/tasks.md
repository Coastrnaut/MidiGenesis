# Tasks: Claude Code CLI as an opt-in, announced studio backend (MG-3588)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli-send-guard.md, quickstart.md
**Tests**: requested (spec SC-001..SC-005); written beside the code, run as the agent's targeted tests (Release only).

## Phase 1: Setup

- [ ] T001 Register the new tests in the build: `core.cli_send_guard` in tests/core/CMakeLists.txt, `qt.claude_cli_studio_entry` in tests/qt (beside test_claude_cli_provider), `gui.cli_send_preview` in tests/gui (offscreen, TIMEOUT 300); new src/ai/*.cpp files join mg_core through the module glob in src/CMakeLists.txt (re-run `cmake --preset` after adding them); add the GUI files to src/gui/CMakeLists.txt

## Phase 2: Foundational (blocks all stories)

- [ ] T002 Write include/midigenesis/ai/cli_send_guard.h: SendFacts, UsageReading (`fiveHourPercent` 0..100, `weeklyPercent` 0..100, `readAt`, `source` "entered" or reader name), CliRouteSettings (`pauseLimitPercent` 1..95 default 95, values above 95 refused `cli.settings.pause_limit`; `callCap` >= 0 default 24; `sizeLimitBytes` 1..400000 default 400000), GuardDecision; no Qt
- [ ] T003 Implement decideSend in src/ai/cli_send_guard.cpp in the contract's order: consent.required, cli.api_key_source, cli.flag_forbidden, cli.request_too_large, cli.calls.cap, cli.usage.unknown (missing or older than 600 s), cli.usage.weekly_stop (>= 79.0, sets the session stop), cli.usage.five_hour_pause (>= pauseLimit), allow
- [ ] T004 [P] Write tests/core/test_cli_send_guard.cpp: one named case per contract row plus boundaries 79.0/78.9 weekly, exactly pauseLimit, 600/601 s freshness, settings validation (96 refused), session stop cleared only by a reading below 79

## Phase 3: User Story 1 - Choose Claude Code and see it announced (P1)

**Independent test**: fake claude; choose the backend, check the announcement, try an action before and after consent; count starts.

- [ ] T005 [US1] Add ProviderEntryPoint::StudioClaudeCli ("studio_claude_cli") in include/midigenesis/qt/provider_factory.h and entryPointName in src/qt/provider_factory.cpp
- [ ] T006 [US1] Lift the fence in src/qt/provider_factory.cpp (lines 230-232): accept claudeCli for ExperimentCli, Test and StudioClaudeCli; keep factory.cli_entry for the rest
- [ ] T007 [P] [US1] Write tests/qt/test_claude_cli_studio_entry.cpp: studio_claude_cli builds; studio_compose_claude and composer_session with a CLI config still fail factory.cli_entry; API and local builds unchanged
- [ ] T008 [US1] Add ProviderChoice::ClaudeCodeCli in src/gui/ai_connection.cpp (never the default; never chosen by detecting a `claude` program) and its route to StudioClaudeCli
- [ ] T009 [US1] Per-project consent naming CLI version and model (FR-003, FR-015) in src/qt/consent.cpp; CLI wording (provider, subscription, what is sent, usage guard) in src/gui/consentdialog.cpp; withdraw action in src/gui/ai_settings_page.cpp
- [ ] T010 [US1] Status text "Claude Code (subscription)" with the CLI version in src/gui/connection_status_indicator.cpp; the "No AI connected. Connect Claude Code or choose local generation using recognized settings." message when the program is missing or not signed in

## Phase 4: User Story 2 - Every send previewed and guarded (P1)

**Independent test**: scripted readings and the fake; sends below, at and above each limit and with unknown usage.

- [ ] T011 [US2] Write src/gui/cli_send_preview.h/.cpp: outbound text byte for byte (system + user), model, reading entry for both percentages with read time and source, calls left, Send/Cancel; Send calls decideSend and starts only on allow
- [ ] T012 [US2] Studio-wide counter and settings (pause limit, cap, size limit, counter reset recorded in the log) in src/gui/ai_settings_page.cpp and the studio settings store
- [ ] T013 [P] [US2] Write tests/gui/test_cli_send_preview.cpp (offscreen): preview shows exact bytes; each refusal shows its code and leaves the fake unstarted; a started attempt increments the counter; cancel after start counts and records `cancelled`

## Phase 5: User Story 3 - Safe and traceable (P1)

**Independent test**: planted variables and the fake; read the call records.

- [ ] T014 [US3] In src/qt/claude_cli_provider.cpp refuse a built argument list containing `--bare` with cli.flag_forbidden before start
- [ ] T015 [US3] Extend the cell record to the studio call record `mg.studio_cli_call/1` (callNumber, projectId, usage readings, outboundSha256, replySha256 plus the existing version, flags, auth mode, model, effort, run end, failure code, mock) in src/qt/claude_cli_provider.cpp and include/midigenesis/qt/claude_cli.h; write it to the project's provider audit port; a refusal before start writes one log line (code, auth mode, variable names only) and no call record (FR-006)
- [ ] T016 [US3] Keep the raw reply text in the project's provider folder, excluded from the portable archive by default (FR-016)
- [ ] T017 [P] [US3] Extend tests/qt/test_claude_cli_provider.cpp: --bare refusal; record fields complete; no variable values in the record or log; API-key variable set gives cli.api_key_source with 0 starts; a failed send is not resent and no other provider runs; a request with two turns, tools or an output schema is refused cli.unsupported_request with 0 starts (FR-010)

## Phase 6: Polish

- [ ] T018 Add audit rows for the three new tests in tests/test-audit.tsv and the census/catalogue regeneration the gate checks need
- [ ] T019 Run the targeted tests of quickstart.md plus `^(governance|docs)\.` and the touched areas (qt, gui, core) through the test token; confirm SC-004's unchanged-path tests pass

## Dependencies

T001 → T002 → T003 → (US1, US2, US3). US2 needs T005..T006 for real sends but its tests use the guard and the fake. US3 is independent of US1/US2 UI.

## Parallel examples

T004, T007, T013, T017 are separate test files and can be written in parallel after T003.

## Implementation strategy

MVP: Phase 2 + US1 + US2 (route usable with guard). US3 completes the amendment's record conditions before any live send.
