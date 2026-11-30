# Tasks: MG-172 Provider settings

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/provider-settings-api.md, quickstart.md
**Tests**: required (constitution §V): tests written and seen failing before `providersettings.h` and the panel changes exist.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-172/` for the red-phase log and gate evidence

## Phase 2: Foundational tests (red first)

- [X] T002 [P] Write `tests/qt/test_provider_settings.cpp`: (a) defaults on a fresh settings file: provider offline, empty models, limits 1024/60/0 (FR-001, FR-002, SC-001); (b) save/load round trip of every field in data-model.md; wrong-typed and unknown values load as defaults (FR-001); (c) `validateModelId`: accepts `my-model_1.2:latest`, rejects empty, spaces, `http://x`, 129 chars, leading `-` (FR-003, rule "1..128 chars, first `[A-Za-z0-9]`, rest `[A-Za-z0-9._:/@-]`"); (d) `validateLimits`: "1..64000", "1..600", "0..10000" boundaries (FR-005); (e) `validateWorkspaceId`: accepts `wrkspc_01JwQvzr7rXLA5AGx3HKfFUJ`, rejects `workspace-1`, `wrkspc_`, `wrkspc_a b`, `wrkspc_x\r\nx`, 65+ chars (FR-010); (f) migration fixtures: legacy `llm/endpoint`+`llm/model` mapped; `claude/apiKey` with fake key moved to an in-memory store and erased (raw file bytes free of it); key-named but invalid value erased, not moved; existing stored key not overwritten; future `providers/version=2` untouched and reported unsupported; second run unchanged (FR-011, SC-003); (g) `capabilitiesFor` per provider and `describeCapabilities` text (FR-006); (h) `claudeConfigFrom` / `localConfigFrom` / `consentRequestFor` carry model, endpoint (empty Claude endpoint -> official origin), limits, network, workspace (FR-012); (i) workspace header against a 127.0.0.1 `MockHttpServer`: present with exact value when set, absent when empty; invalid configured id refused before any connection (FR-010, SC-005); (j) source scan of `src/` and `include/` for Claude model id literals -> 0 hits (FR-002, SC-002); (k) Windows Credential Manager round trip via the panel helper with unique target `MidiGenesis/test-mg172-<pid>` then deleted (FR-007)
- [X] T003 [P] Write `tests/gui/test_provider_panel.cpp` (offscreen, temp settings, in-memory credential store): provider combo default Offline; select Claude, set model/endpoint/limits/workspace, reopen -> restored (US1); invalid model/limits rejected, previous values kept (US1); key field masked, save stores, clears field, status "stored", settings file free of the key; malformed key rejected; remove (US2); local profiles add `192.168.1.20:1234`, reject `8.8.8.8`, `example.org`, `127.0.0.1`, port 0; remove (US3); studio: Claude selected with loopback mock endpoint and LocalOnly mode -> scripted prompter Deny -> `composeWithProvider` == -1, 0 connections; Allow (session) -> job done, mock saw >= 1 request with the workspace header; second call no prompt (US4, FR-009, SC-004); gate reasons for offline / no model / no key (Edge Cases); every QAbstractButton in the Models panel has an accessible name (SC-006)
- [X] T004 Build Debug and record the failing output to `.autonomy/evidence/MG-172/red-phase-build.log`

## Phase 3: User Story 1 - Choose a provider deliberately (P1) MVP

- [X] T005 [US1] Create `include/midigenesis/qt/providersettings.h` and `src/qt/providersettings.cpp`: `ProviderChoice`, `ProviderLimits`, `ProviderSettings`, `kProviderSettingsVersion`, `validateModelId`, `validateLimits`, `loadProviderSettings`, `saveProviderSettings`, `capabilitiesFor`, `describeCapabilities` (FR-001..FR-006)
- [X] T006 [US1] Provider section in `src/gui/panels.h` / `src/gui/panels.cpp` `ModelManager`: `providerKind`, `providerModel`, `providerEndpoint`, limit spin boxes, `providerCapabilities`, `providerStatus`; persistence through `saveProviderSettings`; `providerSettings()`, `providerGateReason()` (FR-001..FR-006)

## Phase 4: User Story 2 - API key entry (P1)

- [X] T007 [US2] `ModelManager::setCredentialStore`, masked `apiKeyField`, `saveApiKey`/`removeApiKey` buttons, `apiKeyStatus`; writes only via `CredentialStore::write` after `validateApiKey`; status texts never contain the key (FR-007)

## Phase 5: User Story 6 - Secure migration (P1)

- [X] T008 [US6] `migrateProviderSettings(QSettings&, CredentialStore*, target)` in `src/qt/providersettings.cpp` with `ProviderMigrationReport`; run at `ModelManager` construction (FR-011)

## Phase 6: User Story 4 - Consent in studio workflows (P1)

- [X] T009 [US4] `claudeConfigFrom`, `localConfigFrom`, `consentRequestFor` in `src/qt/providersettings.cpp`; `ModelManager::claudeConfig(ConsentCheck)` (FR-012)
- [X] T010 [US4] `MainWindow::setConsentPrompter`, `consentStore()`, `composeWithProvider()` in `src/gui/mainwindow.h` / `src/gui/mainwindow.cpp` (default prompter = MG-171 `requestConsent` dialog; revocation counter consent check; local-compatible delegates to `composeWithLocalLlm`); wizard "plan with model" enabled for an available Claude configuration (FR-009)

## Phase 7: User Story 3 - Local profiles UI (P2)

- [X] T011 [US3] `addLocalProfile`/`removeLocalProfile` and the `localProfiles` list in `ModelManager` (canonical private IP literal, port 1..65535, persisted through `saveNetworkSettings`) (FR-008)

## Phase 8: User Story 5 - Workspace id (P3)

- [X] T012 [US5] `validateWorkspaceId` and `ClaudeConfig::workspaceId` in `include/midigenesis/qt/claude.h` / `src/qt/claude.cpp`: header `anthropic-workspace-id` only when non-empty; invalid -> `claude.workspace_invalid` before any connection; `claudeWorkspaceId` field in the panel (FR-010)

## Phase 9: Polish

- [X] T013 Update `docs/security/threat-register.json` (add implemented MG-172 mitigations to T07 endpoint/workspace validation, T09 studio consent and T10 key storage/migration, citing `test_provider_settings` / `test_provider_panel` slots); regenerate `docs/security/threat-model.md`; `python scripts/threat_check.py` clean
- [X] T014 Docs: provider settings paragraph in `docs/security.md` (settings location, no secrets, migration, workspace id)
- [X] T015 Run `test_provider_settings`, `test_provider_panel`, `test_studio`, `test_claude_messages`, `test_credentials`, `test_consent`, `test_consent_dialog`, `test_endpoint_policy` until green; `cmdkey /list` shows no `MidiGenesis/test-mg172` target
- [X] T016 Commit `feat(mg-172): ...`; native gates (Debug, Release, core) on the clean tree; record evidence

## Dependencies

T001 -> T002, T003 -> T004 (red) -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014 -> T015 -> T016.
US1 is the MVP; US2/US6/US4 complete P1; US3 and US5 are independent increments.

## Parallel example

T002 (service tests) and T003 (GUI tests) are different files and can be written together.

## Implementation Strategy

MVP = US1 (selection persisted, offline default). Then key entry and migration (secrets), consent wiring,
local profiles and workspace id.

## Phase 10: Convergence

- [X] T017 Gate the local-compatible branch of `MainWindow::composeWithProvider` (`src/gui/mainwindow.cpp`) on `ModelManager::providerGateReason()` so an empty or invalid local model id returns -1 with no job, and add `test_provider_panel::localProviderNeedsModel` per FR-002 (partial)

## Phase 11: Key-file amendment (owner decision 2026-11-30)

- [X] T018 Persist `keyFilePath` and `selectedAccount` (`providers/claude/keyFile`, `providers/claude/account`) with sanitizers; known schema keys for migration (FR-014)
- [X] T019 Models panel key-file controls with accessible names, startup load and first-account selection, Switch account, add/edit with Save to key file / Save to Credential Manager (FR-013)
- [X] T020 Studio: account-aware credential source and `AccountFailoverProvider` with notices to the panel and status bar (FR-015)
- [X] T021 Tests: `tests/gui/test_key_file_panel.cpp` (offscreen, 127.0.0.1 mock), settings persistence and migration in `tests/qt/test_key_file.cpp`
