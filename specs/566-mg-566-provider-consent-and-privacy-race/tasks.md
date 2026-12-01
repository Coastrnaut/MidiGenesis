# Tasks: MG-566 Provider consent and privacy race

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/consent-race-oracle.md
**Tests**: required (constitution V; first run recorded in .autonomy/evidence/MG-566/)

## Phase 1: Setup

- [X] T001 Place tests/qt/test_fault_consent_race.cpp (globbed) and add in tests/fault_storage.cmake: link mg_workspace_qt, RUN_SERIAL, TIMEOUT 300
- [X] T002 [P] Research note docs/round3/research/mg-566-provider-consent-and-privacy-race.md and source S924 in docs/research/sources.json and source-register.md (reuse S435, S438)

## Phase 2: Foundational

- [X] T003 Fixtures in tests/qt/test_fault_consent_race.cpp: song file with session and task; pipeline (factory, consent store in a temp settings file, consent request for 127.0.0.1, local chain with LoopbackConsent::Require); journaled request helper (intent, dispatch, receipt or failure)

## Phase 3: User Story 1 - withdrawal stops everything new (P1)

- [X] T004 [US1] Slot `completedRunningQueuedThenSwitchAndRestart` part 1: completed + stored, running revoked by a timer while held, 2 queued refused; checkpoints per contracts/consent-race-oracle.md
- [X] T005 [US1] Record the first run in .autonomy/evidence/MG-566/red-phase.log (any violation becomes a repair task)

## Phase 4: User Story 2 - switch and restart (P1)

- [X] T006 [US2] Part 2 of the same slot: branch switch with an edit, restart with a reloaded consent store and recovery scan, new chain refused, stored result present, new session grant sends exactly one request

## Phase 5: User Story 3 - minimized payload (P2)

- [X] T007 [US3] Slot `payloadMinimizedAndRedacted`: body == preview, redaction report counts, no secret/path/e-mail/transcript text, two messages, refused after withdrawal

## Phase 6: Polish

- [X] T008 Release build + targeted ctest (consent race, consent, consent gate, provider integration gate, request journal); evidence README in .autonomy/evidence/MG-566/
- [X] T009 `python -I scripts/research_check.py` and `ctest -R "^(governance|docs)\."`

## Dependencies

T001-T003 -> T004 -> T005 -> T006 -> T007 -> T008/T009.

## Phase 7: Convergence

- [X] T010 Add slot `sessionGrantEndsAtRestart` in tests/qt/test_fault_consent_race.cpp (session grant, reload the consent store from the same settings file: no grant, the chain refuses, nothing reaches the server) per Spec Edge Cases (partial)
