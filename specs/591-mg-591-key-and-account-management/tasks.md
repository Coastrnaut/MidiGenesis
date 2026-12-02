---

description: "Task list for MG-591 Key and account management"
---

# Tasks: MG-591 Key and account management

**Input**: Design documents from `specs/591-mg-591-key-and-account-management/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/ai-account.md
**Tests**: test-first (constitution V); red logs in `.autonomy/evidence/MG-591/`. Key-shaped fixtures contain "fake".

## Phase 1: Setup

- [X] T001 Declare `PrivacySummaryInput/Statement/Summary`, `describeWhatIsSent`, `privacySummaryText` with stubs in include/midigenesis/ai/privacy_summary.h and src/ai/privacy_summary.cpp; declare `AiAccountService`, `KeyState`, `KeyTestResult`, `KeyTester`, `privacyInputFor` with stubs in include/midigenesis/qt/ai_account.h and src/qt/ai_account.cpp; declare `AiSettingsPage` with stubs in src/gui/ai_settings_page.{h,cpp}
- [X] T002 Write tests/core_standalone/privacy_summary_check.cpp (offline, Claude default, sharing on, raw media, local loopback and remote, transcripts; each statement checked against minimalScoreContext/redactText) and register `core.privacy_summary` in tests/CMakeLists.txt
- [X] T003 [P] Write tests/qt/test_ai_account.cpp (real Credential Manager removal with a unique fake target `MidiGenesis/test/mg591-<uuid>` and cleanup; replace validation; tester and redaction; failed removal; local update/remove with token; privacy input)
- [X] T004 [P] Write tests/gui/test_ai_settings_page.cpp (key replace/test/remove through buttons, detection on open with a scripted runner, use detected model, local save/remove, privacy text per provider, key never in texts or accessible properties)
- [X] T005 Record the red runs in .autonomy/evidence/MG-591/

## Phase 2: Foundational

- [X] T006 Implement `describeWhatIsSent` / `privacySummaryText` in src/ai/privacy_summary.cpp from the policy fields (caps clamped like minimalScoreContext: 500..100000) and `retentionDisclosure`

## Phase 3: User Story 1 - Replace and remove the key (P1)

- [X] T007 [US1] Implement `keyState`, `replaceKey` (validateApiKey, registerSessionSecret, write), `testKey` (key.missing / key.invalid_format / key.no_tester / tester result redacted), `removeKey` (remove then read back; cred.remove_failed) in src/qt/ai_account.cpp
- [X] T008 [US1] Implement the Claude key group of src/gui/ai_settings_page.cpp (password input cleared after every action, key test on a worker thread, destructor waits for a running test)

## Phase 4: User Story 2 - What is sent and to whom (P1)

- [X] T009 [US2] Implement `privacyInputFor` (destination host[:port] only) in src/qt/ai_account.cpp and the read-only summary in src/gui/ai_settings_page.cpp refreshed after every settings change

## Phase 5: User Story 3 - Local connection (P2)

- [X] T010 [US3] Implement `updateLocalConnection` (loopback only, validateModelId, validateLocalModelSettings) and `removeLocalConnection` (provider local → offline, token deleted) in src/qt/ai_account.cpp
- [X] T011 [US3] Implement the local group of src/gui/ai_settings_page.cpp (Detect via `LocalDetectService` with trigger AiSettingsOpened and the endpoint token source; detection once on first show; "Use local model <name>" applies `applyLocalOffer` on click)
- [X] T012 [US3] Add the "AI settings" status-bar button (`aiSettingsButton`) and `openAiSettings()` to src/gui/ai_connection_wiring.{h,cpp}; extend tests/gui/test_ai_connection_wiring.cpp

## Phase 6: Polish

- [X] T013 [P] Document the AI settings page in docs/guides/provider-operations.md
- [X] T014 [P] Add S1043 to the source register; write docs/round4/research/mg-591-key-and-account-management.md; run `python -I scripts/research_check.py`
- [X] T015 Build Release and core Release (-j 6); run core.privacy_summary, test_ai_account, test_ai_settings_page, test_ai_connection_wiring, test_credentials, test_privacy and governance/docs; save logs in .autonomy/evidence/MG-591/

## Dependencies

T001 → T002..T005 (red) → T006 → T007..T012 → T013..T015.

## Parallel opportunities

T003/T004 (different test files); T013/T014 (docs).

## Implementation strategy

MVP = US1 + US2 (both P1); US3 follows on the same page.

## Requirement → test map

| Requirement | Test |
|---|---|
| FR-001 | test_ai_settings_page (all groups on one page) |
| FR-002 | test_ai_account replaceValidatesAndNeverEchoes; page keyReplaceTestRemove |
| FR-003 | test_ai_account testKeyUsesTesterAndRedacts; page keyReplaceTestRemove / outcomesArePostedAndKeyNeverShown |
| FR-004 | test_ai_account removalDeletesTheCredentialManagerEntry, removeKeyReportsLeftovers |
| FR-005 | test_ai_account localConnectionUpdateAndRemove; page localSaveAndRemove |
| FR-006 | page detectOnOpenAndUseOffer |
| FR-007 | core.privacy_summary; page privacyTextFollowsProvider |
| FR-008 | page outcomesArePostedAndKeyNeverShown |
| FR-009 | page outcomesArePostedAndKeyNeverShown; test_ai_account (redaction) |
| FR-010 | page keyReplaceTestRemove (asynchronous test) |
