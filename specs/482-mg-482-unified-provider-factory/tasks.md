# Tasks: MG-482 Unified provider factory

**Input**: Design documents from `specs/482-mg-482-unified-provider-factory/` (plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md)
**Tests**: Required (constitution V, test-first). Every test task precedes its implementation, and a red-phase log is recorded.

## Phase 1: Setup

- [X] T001 Record the base revision and configure the tree; save the log to .autonomy/evidence/MG-482/configure.log
- [X] T002 [P] Register sources S400-S403 in docs/research/sources.json and docs/research/source-register.md, and allow Round 3 feature ids in scripts/research_check.py; run `python -I scripts/research_check.py`

## Phase 2: Foundational (tests first)

- [X] T003 [P] Write tests/qt/test_provider_factory.cpp against contracts/provider-factory.md: layer order `validation, audit, privacy, budget, consent_gate, account_failover, adapter`; `factory.adapter_config` (both or neither config); `factory.consent_incomplete`; `factory.consent_missing` with a mock adapter whose capabilities require consent; a loopback local config needs no consent; observer record per build; `complete()` semantics
- [X] T004 [P] Write the negative architecture tests in tests/scripts/test_arch_check.py for the rules `provider-adapter-factory-only` (declaration, temporary, `new`, `make_shared`, `make_unique`, in src and tests/tools; allowed in src/qt/provider_factory.cpp) and `network-objects-transport-only` (QNetworkAccessManager outside src/qt/llm.cpp)
- [X] T005 Build and run T003/T004 before any implementation; save the red-phase logs to .autonomy/evidence/MG-482/red-phase-build.log and red-phase-arch.log
- [X] T006 Implement include/midigenesis/qt/provider_factory.h and src/qt/provider_factory.cpp (ProviderEntryPoint, ProviderChainOptions, ChainRecord, ProviderChain, ProviderFactory, validation layer, default budget `maxRateLimitRetries = 0`, own hash-only audit when none is given)

## Phase 3: User Story 1 - every request takes the same protected path (P1)

**Independent test**: tests/gui/test_provider_entrypoints.cpp shows each of the five entry points producing one observer record with its entry name.

- [X] T007 [US1] Write tests/gui/test_provider_entrypoints.cpp: a MainWindow with a mock adapter builder on its factory; trigger composeWithProvider (Claude), composeWithLocalLlm, the composer-session supplier, ProviderStudio::checkStatus (Local and Claude) and ModelManager::testConnection; assert the observer entries, the full layer lists and that the mock received the requests; offline creates no record
- [X] T008 [US1] Migrate src/gui/mainwindow.{h,cpp}: own `qt::ProviderFactory`, expose `providerFactory()`; composeWithProvider/composeWithLocalLlm build chains on the job thread (embedded consent check, account pool for Claude); the session supplier builds with a consent gate (store and `consentRequestFor`)
- [X] T009 [US1] Migrate ModelManager::testConnection in src/gui/panels.{h,cpp} to `chain->complete()` via `setProviderFactory()` (keep the message text, the model and the elapsed time)
- [X] T010 [US1] Migrate ProviderStudio::runProvider in src/gui/provider_studio.{h,cpp} to the factory (privacy prefs, call budget, prices, approver, account label, failover pool)
- [X] T011 [US1] Migrate tests/tools/provider_smoke_lib.cpp (scope guard as the inner guard, its audit, consent gate, budget) and tests/tools/hybrid_run_lib.cpp to the factory
- [X] T012 [US1] Remove the temporary adapter from src/qt/localserver.cpp (derive `requiresConsent` from the loopback check)

## Phase 4: User Story 2 - the build refuses a new bypass (P1)

- [X] T013 [US2] Add `construct_rules` to docs/architecture/dependency-rules.json and implement the rule evaluation plus the ADR check in scripts/arch_check.py
- [X] T014 [US2] Write docs/architecture/adr/0007-unified-provider-factory.md (Status Accepted, Context, Decision, Consequences, Rules listing both ids)
- [X] T015 [US2] Run `python -I scripts/arch_check.py` on the tree (clean) and the governance tests; save the log under .autonomy/evidence/MG-482/

## Phase 5: User Story 3 - failover stays narrow (P2)

- [X] T016 [US3] In tests/qt/test_provider_factory.cpp, add a scripted Claude-kind mock with a two-account pool: 401 and 403 switch once, while 429, 400 spend_limit and 529 never switch

## Phase 6: User Story 4 - consent behaviour documented (P2)

- [X] T017 [US4] In tests/qt/test_provider_factory.cpp: a remote mock with a store and no grant gives consent_required and the adapter calls stay 0; budget exhaustion and an invalid request never reach the adapter
- [X] T018 [US4] Document the pipeline, the consent sources and the loopback rule in docs/guides/provider-operations.md

## Phase 7: Polish & verification

- [X] T019 Release build (/W4 /WX; the Debug build is skipped in worktrees by the lead rule of 2026-11-30 and compiled by the lead gate and CI); targeted Release ctest of the quickstart list; core-only build and core ctest; logs and README under .autonomy/evidence/MG-482/
- [X] T020 Scoped commit for MG-482 (no attribution trailers)

## Dependencies

T001 → T003/T004 → T005 → T006 → US1 (T007 → T008..T012) and US2 (T013 → T014 → T015) → US3/US4 → T019 → T020.
Parallel: T003 with T004; T009, T010 and T011 touch disjoint files once T006 is done.

## Requirement map

FR-001/010 → T004, T013-T015; FR-002 → T003, T006; FR-003/004 → T003, T017; FR-005 → T016; FR-006/007 → T003; FR-008 → T007-T011; FR-009 → T003, T007; FR-011 → T007 plus the existing regression suites in T019; FR-012 → T003.

## Implementation strategy

MVP = Phase 2 plus US1 and US2 (the factory, the migrations and the guard). US3 and US4 add negative coverage using existing decorators.

## Phase 8: Convergence

- [X] T021 Prove the validation layer's response check independently of the mock: add a raw (non-validating) test adapter that returns malformed tool calls and assert `provider.malformed` from the chain, in tests/qt/test_provider_factory.cpp per FR-002 / Edge Cases (partial)
- [X] T022 Record the MainWindow destruction-order change (the composer session panel is destroyed before the consent store so a chain's consent gate never touches a destroyed store) in .autonomy/evidence/MG-482/README.md and justify it as required by FR-008 per plan: thread and lifetime boundaries (unrequested)
