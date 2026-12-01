# Tasks: MG-493 Provider failover policy

**Input**: specs/493-mg-493-provider-failover-policy/ (plan, spec, data-model, contracts/failover-policy.md, research)
**Tests**: required (constitution V), written first.

## Phase 1: Setup

- [X] T001 Confirm MG-485..492 are committed; review AccountFailoverProvider (src/ai/keyfile.cpp) and the MG-177 spend-limit mapping (src/ai/resilience.cpp) as the unchanged behaviour to honour

## Phase 2: Foundational (tests first)

- [X] T002 Declare FailoverAction, PauseReason, PauseChoice, FailoverDecision and decideFailover in include/midigenesis/ai/failover_policy.h
- [X] T003 Declare ProviderPauseLog, PauseResolution, PauseOutcome, ProviderPausePort, DirectPausePort, QueuedPausePort and FailoverPolicyProvider in include/midigenesis/workspace/provider_pause.h (events "provider.paused" / "provider.pause_resolved", subject = attempt id)
- [X] T004 [P] Write tests/core_standalone/failover_policy_check.cpp (decision table for every FailureKind; decorator: not retryable, one inner call, pause recorded with attempt; log: pending, user-only, single resolution, profile and consent rules, wait-and-retry reserves a new attempt and is refused when the budget is exhausted)
- [X] T005 [P] Add factory tests to tests/qt/test_provider_factory.cpp (429/529/spend through the full chain with two fake key-file accounts: one adapter call, active account unchanged, pause stored; 401 still switches) and a restart case to tests/workspace_qt/test_provider_budget_sqlite.cpp (pending pause survives reopen)
- [X] T006 Register core.failover_policy_standalone in tests/CMakeLists.txt; record red phase in .autonomy/evidence/MG-493/red-phase-build.log

## Phase 3: User Story 1 - limits pause and wait (P1)

- [X] T007 [US1] Implement decideFailover in src/ai/failover_policy.cpp
- [X] T008 [US1] Implement FailoverPolicyProvider and ProviderPauseLog::record/pending in src/workspace/provider_pause.cpp
- [X] T009 [US1] Add the optional failover_policy layer between budget and persistent_budget in include/midigenesis/qt/provider_factory.h and src/qt/provider_factory.cpp

## Phase 4: User Story 2 - authorized, accounted choice (P1)

- [X] T010 [US2] Implement ProviderPauseLog::resolve (user only, once, switch-provider rules, wait-and-retry reservation through ProviderBudgetLedger) and the ports in src/workspace/provider_pause.cpp

## Phase 5: User Story 3 - authentication unchanged (P2)

- [X] T011 [US3] Keep AccountFailoverProvider untouched; the decision for 401/403 reports KeyFailover only with key-file accounts (covered by T004/T005)

## Phase 6: Polish

- [X] T012 docs/round3/research/mg-493-provider-failover-policy.md (S400, S531 reused), docs/guides/provider-operations.md section, feature map entry
- [X] T013 Release build -j 16, targeted ctest, core-only build and ctest; logs in .autonomy/evidence/MG-493/
- [X] T014 Commit MG-493 scoped

## Dependencies

T001 -> T002/T003 -> T004/T005 [P] -> T006 (red) -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014.

## Implementation strategy

MVP = US1 (no automatic behaviour; pause recorded). US2 adds authorized resolution and accounting.
