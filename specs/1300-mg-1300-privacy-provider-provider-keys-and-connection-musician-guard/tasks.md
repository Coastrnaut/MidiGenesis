# Tasks: Provider key and connection guards (MG-1300)

**Input**: Design documents from `specs/1300-mg-1300-privacy-provider-provider-keys-and-connection-musician-guard/`

**Tests**: requested by the acceptance criteria (each AC has a check and a plant).

## Phase 1: Setup

- [ ] T001 Register `backlog.cap_0014.ac02_wrong_value_zero_calls` and `backlog.cap_0014.ac03_statuses_apart` (program `provider_key_guard_check`, linked to mg_core) in tests/core/CMakeLists.txt before the MG-1101 anchor

## Phase 2: Foundational

- [ ] T002 Add `KeyShapeIssue` (None, Empty, TooShort, TooLong, BadCharacters, WrongProvider, Url), `keyShapeIssue`, `keyShapeIssueName`, `ConnectError::reason`, `RecoveryOffer` and `connectRecoveryOffers` to include/midigenesis/ai/claude_connect.h

## Phase 3: User Story 2 - wrong value refused before any send (P1)

**Independent test**: counting mock model list; wrong-provider and url values give 0 calls.

- [ ] T003 [US2] Implement keyShapeIssue (prefixes sk-proj-, sk-svcacct-, sk-or-, AIza, gsk_, xai-, hf_, pplx-; url = contains "://" or starts with www., console.anthropic.com, api.anthropic.com, claude.ai, any case) in validateKeyShape with redacted messages, and set `error.reason` in ClaudeConnector::validate, in src/ai/provider/claude_connect.cpp
- [ ] T004 [US2] Write AC-2 cases (wrong provider, url with and without scheme, Claude-shaped key still lists, post-contact plant with 1 call) in tests/core_standalone/provider_key_guard_check.cpp

## Phase 4: User Story 3 - statuses apart, separate generation consent (P1)

**Independent test**: tied listing, invalid plan from the real plan checker.

- [ ] T005 [P] [US3] Implement ProviderReadiness, readinessFromListing (tie = same lifecycle rank, created date and line, non-retired), recordPlanCheck, connectionStatusLine, planStatusLine, mayStartTestGeneration (connect.not_listed, connect.plan_invalid, connect.generation_consent) in include/midigenesis/ai/provider_readiness.h and src/ai/provider/provider_readiness.cpp
- [ ] T006 [US3] Write AC-3 cases (ambiguity named, plan "not checked" then "invalid" with first reason code from checkLlmPlanReply, generation refused without consent, refused with invalid plan, allowed with consent and valid plan) in tests/core_standalone/provider_key_guard_check.cpp

## Phase 5: User Story 1 - no keyring, no key in any file (P1)

**Independent test**: mock unavailable backend, canary search of the run folder.

- [ ] T007 [US1] Write tests/qt/key_custody_recovery_check.cpp (registered as backlog.cap_0014.ac01_keyring_unavailable_no_canary in tests/qt/CMakeLists.txt): StudioConnectCommitPort over SecretServiceCredentialStore with an Unavailable (and a Locked) mock backend; connect fails StoreFailed; connectRecoveryOffers == {work_offline, local_model}; after closing all objects no file under the run folder contains the canary; plaintext-fallback plant store is found

## Phase 6: Polish

- [ ] T008 Build mg_core_tests and mg_qt_tests; run `backlog\.cap_0014\.|backlog\.cap_0014\.ac01|test_claude_connect|test_credentials` and record the results in quickstart.md

## Dependencies

T001, T002 → T003 → T004; T002 → T005 → T006; T002 → T007; all → T008. US2, US3 and US1 are otherwise independent.

## Parallel example

T005 (readiness files) can run beside T003 (claude_connect.cpp).

## Implementation strategy

MVP: US2 (pure core refusal). Then US3, then US1 (Qt test).
