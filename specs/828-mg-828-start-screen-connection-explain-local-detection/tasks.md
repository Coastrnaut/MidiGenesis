# Tasks: Start-screen connection: explain local detection, cancel restores the offer

**Input**: Design documents from `specs/828-mg-828-start-screen-connection-explain-local-detection/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/connection-flow.md, quickstart.md

**Tests**: required (preamble S5): every acceptance scenario has a test task that fails before the implementation it
guards. Named tests: `gui.r6_connect_local_not_ready_explained`, `gui.r6_connect_cancel_restores_offer`,
`core.r6_online_offer_withdraw`.

All paths are relative to the slot `C:\GIT\MidiGenesis\.claude\worktrees\slot-5`. US3 (core withdraw) is all three
stories' prerequisite, so it runs first although all stories are P1.

## Phase 1: Setup

- [ ] T001 Merge main into the slot (committed at once) and configure Release with `cmake --preset windows-msvc` (CMake files change in T003/T004)

## Phase 2: Foundational (test registration)

- [ ] T002 Declare the core API stubs `OfferSnapshot`, `OnlineOfferPolicy::snapshot()` and `OnlineOfferPolicy::withdraw(const OfferSnapshot&)` in include/midigenesis/ai/online_offer.h with a `withdraw` body in src/ai/online_offer.cpp that returns `offer.not_accepted` unconditionally (so the core test compiles and fails first)
- [ ] T003 [P] Register `core.r6_online_offer_withdraw` (`mg_core_tests r6_online_offer_withdraw_check`, PASS_REGULAR_EXPRESSION `r6_online_offer_withdraw_check: OK`) in tests/core/CMakeLists.txt
- [ ] T004 [P] Register `gui.r6_connect_local_not_ready_explained` and `gui.r6_connect_cancel_restores_offer` (`mg_studio_tests r6_connect_flow <slot>`, offscreen, Qt bin PATH, RUN_SERIAL, TIMEOUT 300) for the program tests/gui/r6_connect_flow.cpp in tests/qt/CMakeLists.txt

## Phase 3: User Story 3 - Withdrawing an acceptance in the policy (P1)

**Goal**: Qt-free `withdraw(snapshot)` restoring mode, choice and target without an announcement.
**Independent test**: `core.r6_online_offer_withdraw`.

- [ ] T005 [US3] Write tests/core_standalone/r6_online_offer_withdraw_check.cpp covering US3-1 (offered -> accept -> withdraw = offered, no target, previous choice, 0 new announcements), US3-2 (offline, fallback and connected starting states restored, announcement count unchanged), US3-3 (two accepts in one journey), US3-4 (connected or fallback after the snapshot -> `offer.not_accepted`, nothing changes), US3-5 (snapshot accepted/connected without target -> `offer.invalid_snapshot`, nothing changes); build and run it: it must FAIL against the T002 stub (record in evidence)
- [ ] T006 [US3] Implement `snapshot()` and `withdraw()` in src/ai/online_offer.cpp per data-model.md ("allowed only while the current mode is accepted"; "required when mode is accepted or connected"); rebuild, `core.r6_online_offer_withdraw` passes and `core.online_offer` stays green

## Phase 4: User Story 1 - The person sees why the local model was not offered (P1)

**Goal**: not-ready detection sentence + Open AI settings + Compose offline in the Connect Claude step.
**Independent test**: `gui.r6_connect_local_not_ready_explained`.

- [ ] T007 [US1] Write slot `localNotReadyExplained` in tests/gui/r6_connect_flow.cpp: real studio2 MainWindow over a temp dir, scripted detect runner per state (NoServer, NoChatModel, SeveralModels, TokenRequired, Malformed) via `StudioAiConnection::setDetectRunner`, scripted MOCK models port (0 calls), provider-factory observer (0 chains); start screen Compose with AI -> `connectClaudeStatus` contains `qt::detectStateText(state)`, `connectClaudeOpenAiSettings` and `connectClaudeComposeOffline` visible with non-empty accessible names (US1-1, US1-2); Compose offline -> mode Offline with exactly one new announcement (US1-3); Open AI settings -> AI settings page shown and mode back to Offered (US1-4); build and run: it must FAIL before T008-T010 (record in evidence)
- [ ] T008 [US1] Add `showLocalDetection(const QString&)`, the hidden buttons `connectClaudeOpenAiSettings` ("Open AI &settings") and `connectClaudeComposeOffline` ("Compose &offline") with accessible names, not auto-default, in the tab order after Cancel, and the signals `openAiSettingsRequested()` / `composeOfflineRequested()` in src/gui/connect_claude_dialog.h and src/gui/connect_claude_dialog.cpp
- [ ] T009 [US1] Add `bool offlineChosen = false` to `ConnectionOutcome` in src/gui/ai_connection_flow.h; handle it in `StartScreenDialog::onOutcome` (src/gui/start_screen.cpp: Cancelled + offlineChosen -> `composeOffline()`) and in `StudioShell::connectAi` (src/gui/studio_shell.cpp: chooseOffline, store Offline, post the announcement)
- [ ] T010 [US1] In src/gui/ai_connection.cpp `StudioConnectionFlow`: snapshot policy and Claude-accepted flag in `start()`, `onDetected` passes `qt::detectStateText(r.state)` to `openClaude(note)`, wire the two dialog signals (disconnect `finished`, close dialog, withdraw, finish; Open AI settings then calls the window's `AiConnectionWiring::openAiSettings()`); add `StudioAiConnection::withdrawClaudeAccepted()` in src/gui/ai_connection.h; rebuild, `gui.r6_connect_local_not_ready_explained` passes

## Phase 5: User Story 2 - Cancel leaves the session exactly as it was (P1)

**Goal**: Cancel restores the pre-journey offer state and the key-check flag.
**Independent test**: `gui.r6_connect_cancel_restores_offer`.

- [ ] T011 [US2] Write slot `cancelRestoresOffer` in tests/gui/r6_connect_flow.cpp: (US2-1) NoServer runner, start screen Compose with AI, Cancel the Connect Claude dialog -> mode Offered, `stateLabel()` text starts with "Not connected", `claudeChecker()()` refuses with `offer.not_accepted`, `contactAllowedForClaude()` false; (US2-2) Found runner with a scripted offer, Cancel the local-model offer -> mode and target equal the pre-journey values; (US2-3) session made offline first, File > Connect AI (`StudioShell::connectAi`), Cancel -> mode Offline, announcement count unchanged; (US2-4) 0 model-list calls, 0 chains; build and run: it must FAIL before T012 (record in evidence; the Cancel paths fail on mode Accepted)
- [ ] T012 [US2] In src/gui/ai_connection.cpp make `cancelled()` call the withdraw helper (policy `withdraw(before_)` and, when the flag was false before, `withdrawClaudeAccepted()`) before finishing Cancelled; rebuild, `gui.r6_connect_cancel_restores_offer` passes

## Phase 6: Polish and evidence

- [ ] T013 Merge main again (committed at once), re-run `cmake --preset windows-msvc`, build Release at below-normal priority with `-j 8`
- [ ] T014 Test-count check: `ctest --preset windows-msvc-release -N -R "^(gui\.r6_connect_local_not_ready_explained|gui\.r6_connect_cancel_restores_offer|core\.r6_online_offer_withdraw)"` reports `Total Tests: 3`; run the three named tests (escaped regex per P5)
- [ ] T015 Run the existing neighbours `test_start_screen`, `test_ai_connection_e2e`, `test_connect_claude_dialog`, `core.online_offer` and `^(governance|docs)\.` (Release)
- [ ] T016 Full Release ctest `ctest --preset windows-msvc-release -j 8` at below-normal priority; rerun load-related timeouts alone; core-release build and tests: skipped in the slot (B6, gate covers)
- [ ] T017 Write .autonomy/evidence/MG-828/connection-flow.md (commands, exit codes, log sha256, revision, failing-first runs, full-suite counts)
- [ ] T018 Confirm `grep -c "\- \[ \]" specs/828-mg-828-start-screen-connection-explain-local-detection/checklists/*.md` prints 0 for each file; commit; slot clean; P9 report

## Dependencies

- T001 -> T002 -> T003/T004 -> US3 (T005-T006) -> US1 (T007-T010) -> US2 (T011-T012) -> Polish (T013-T018).
- US1 and US2 both edit src/gui/ai_connection.cpp, so they run in sequence.

## Parallel examples

- T003 and T004 touch different CMake files ([P]).
- No other parallelism: the GUI stories share ai_connection.cpp and the test program.

## Implementation strategy

MVP = US3 + US2 (the owner-rule fix: Cancel never leaves an acceptance), then US1. Commit WIP after each phase.
