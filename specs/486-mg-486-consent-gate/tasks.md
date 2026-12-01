# Tasks: MG-486 Consent gate

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/consent-policy.md, quickstart.md
**Tests**: required (constitution V, test-first). Record a red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Create the evidence folder .autonomy/evidence/MG-486/ and the research note docs/round3/research/mg-486-consent-gate.md with source S435 (register it in docs/research/sources.json and docs/research/source-register.md)

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/unit/test_consent_policy.cpp: consentRequired for every kind × remote × policy × action, the rule that the action never exempts, applyConsentPolicy only ever setting requiresConsent, and name/parse with fail-closed parsing ("exempt" -> Exempt; anything else -> Require)
- [X] T003 [P] Write tests/qt/test_consent_gate.cpp: per-entry-point zero connections without a grant, model listing under require, factory consent_missing under require, revoke then re-grant on the same chain (1 connection in total), restart (new store after a session grant: 0 connections), default exempt unchanged, ChainRecord consent fields, capabilitiesFor agreement
- [X] T004 Build Release and save the failing (red) build log to .autonomy/evidence/MG-486/red-phase-build.log

## Phase 3: User Story 1 - nothing contacted without consent (P1)

- [X] T005 [US1] Add include/midigenesis/ai/consent_policy.h and src/ai/consent_policy.cpp (Qt-free) as in contracts/consent-policy.md
- [X] T006 [US1] Add a trailing `mg::ai::ConsentPolicy consentPolicy` to LlmEndpointConfig in include/midigenesis/qt/llm.h; OpenAiCompatibleProvider::capabilities() applies it in src/qt/llm.cpp
- [X] T007 [US1] listCompatibleModels in src/qt/localserver.cpp uses consentRequired(LocalCompatible, !loopback, policy, ModelList)
- [X] T008 [US1] ProviderFactory::build in src/qt/provider_factory.cpp: required = adapter caps or policy rule (action from the entry point); refuse factory.consent_missing; pass alwaysRequire to the gate; fill ChainRecord.consentRequired and consentSource in include/midigenesis/qt/provider_factory.h
- [X] T009 [US1] ConsentGatedProvider constructor flag alwaysRequire in include/midigenesis/qt/consent.h and src/qt/consent.cpp

## Phase 4: User Story 2 - revocation final, no re-authorization on resume (P1)

- [X] T010 [US2] Add the construct rule consent-grant-user-sites-only to docs/architecture/dependency-rules.json and note it in docs/architecture/adr/0007-unified-provider-factory.md
- [X] T011 [US2] Add a negative case to tests/scripts/test_arch_check.py: a `.grant(` call in src/orchestration is reported under the new rule

## Phase 5: User Story 3 - explicit loopback policy setting (P2)

- [X] T012 [US3] ProviderSettings::loopbackConsent with load/save under providers/consent/loopback ("exempt" | "require"; missing -> exempt, anything else -> require); localConfigFrom copies it and capabilitiesFor applies it (include/midigenesis/qt/providersettings.h, src/qt/providersettings.cpp)
- [X] T013 [US3] Settings round trip and fail-closed load case (implemented in tests/qt/test_consent_gate.cpp policyPersistsAndCapabilitiesAgree, next to the capability agreement checks)
- [X] T014 [US3] Models panel checkbox "Ask before contacting model servers on this computer" with an accessible name; approvedLlm() copies the policy (src/gui/panels.h, src/gui/panels.cpp)
- [X] T015 [US3] MainWindow::composeWithLocalLlm prompts through a shared ensureConsent helper when consent is required, and the composer-session supplier adds the consent store/request for local routes under require (src/gui/mainwindow.cpp, src/gui/mainwindow.h)

## Phase 6: Polish

- [X] T016 Qt-free smoke of the rule in tests/core_standalone/provider_routing_check.cpp
- [X] T017 Update docs/guides/provider-operations.md (consent policy section)
- [X] T018 Release build, targeted ctest, arch check, core-only build and test; save logs and README in .autonomy/evidence/MG-486/

## Dependencies

T001 → T002/T003 (parallel) → T004 → T005 → T006..T009 → T010..T011 → T012..T015 → T016..T018. US2 depends on US1's factory changes; US3 depends on US1's config field.

## Parallel examples

- T002 and T003 (separate test files).
- T010/T011 (architecture rule) in parallel with T012/T013 (settings).

## Implementation strategy

MVP: US1 (the single rule, enforced by the factory, the adapter and model listing). Then US2 (the rule that limits who writes grants), then US3 (the user-facing setting and prompts).

## Phase 7: Convergence

- [X] T019 Add a composer-session case to tests/gui/test_provider_entrypoints.cpp: a local route under the "require" loopback policy prompts (decline = offline, 0 adapter sends; allow = consent_gate layer, consentSource "gate") per FR-009, US1/AC1 (partial)
