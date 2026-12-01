# Tasks: MG-496 Provider integration gate

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/provider-gate.md, quickstart.md
**Tests**: the feature is a test gate (constitution V)

## Phase 1: Setup

- [X] T001 Register sources S793..S794 in docs/research/sources.json, docs/research/source-register.md and the review inventory docs/round3/research/research-review.md; notes in docs/round3/research/mg-496-provider-integration-gate.md
- [X] T002 Link the gate target with mg_workspace_qt and mg_mcp in tests/CMakeLists.txt (tests/qt glob adds `test_provider_integration_gate`)

## Phase 2: Foundational

- [X] T003 Write gate fixtures in tests/qt/test_provider_integration_gate.cpp: temporary SQLite project with a seeded song (Bass track), scripted Claude-like and Qwen-like adapters through `ProviderFactory::setAdapterBuilder` (mock flagged), consent store on a temporary settings file, durable fingerprint (events, ledger attempts, audit rows, journal attempts/entries, branches and heads, proposals) and transport counter snapshot
- [X] T004 Record the red phase (gate run before fixes) in .autonomy/evidence/MG-496/red-phase.log

## Phase 3: User Story 1 - pipeline end to end (P1)

- [X] T005 [US1] Slot `offlineNeedsNoNetwork`: offline generation with no provider; transport counters unchanged
- [X] T006 [US1] Slot `claudeRequestConsentRevokeAndDurability`: linked journal intent + adopted reservation through a DurablePolicy Claude chain, receipt as proposal, audit row; revoke -> refused before adapter, uncharged; fingerprint equal after reopen; read-only reopen writes nothing
- [X] T007 [US1] Slot `pauseThenSwitchToLocal`: 429 -> pause; switch without consent refused; person switch with consent; MG-494 switchProvider on an orchestration task; one request to the Qwen-like chain, none retried at Claude

## Phase 4: User Story 2 - curated tool loops (P1)

- [X] T008 [US2] Slots `curatedToolLoopClaude` / `curatedToolLoopQwen`: `bass_specialist` tools through a durable tool loop over each chain; read + propose run once; proposal on a draft branch; main unchanged; unknown tool refused; per-turn bound; audit rows list offered tool names; one ledger row per send
- [X] T009 [US2] Slot `toolLoopLockAndGrantChecks`: locked Bass track -> propose refused, no candidate; `independent_critic` has no propose tool
- [X] T010 [US2] Slot `toolLoopNeverBypassesConsentOrBudget`: revocation between turns and a two-request budget stop the loop before the adapter; no further tool run

## Phase 5: User Story 3 - honest evidence (P2)

- [X] T011 [US3] Slot `gateReport`: print `provider_gate_report:` JSON (schema mg.provider.gate/1; network deltas 0; all exchanges mock; real_provider_calls 0; real_smoke owner_pending)

## Phase 6: Polish

- [X] T012 Release build + gate + provider regression ctest (-j 16), core-only build + core ctest; logs in .autonomy/evidence/MG-496/
- [X] T013 `python -I scripts/research_check.py`, `python -I scripts/research_review_check.py`, governance/docs ctest
- [X] T014 Optional real smoke handed to the ledger real-validation sub-gate (NOT performed here; owner-pending): Claude key or LM Studio qwen/qwen3.8-27b through the MG-181 smoke tool after explicit owner approval of consent and spend

## Dependencies

T001..T004 -> US1 and US2 (same test file: sequential) -> US3 -> Polish. MVP: US1 + US2.

## Phase 7: Convergence

- [X] T015 In pauseThenSwitchToLocal reassign a queued orchestration task to the local profile through orch::ResumeRouter::switchProvider (person, consent confirmed), in tests/qt/test_provider_integration_gate.cpp per T007 (partial)
- [X] T016 Check that switchProvider refuses the switch without consent confirmation and nothing is sent, per Edge Cases (partial)
