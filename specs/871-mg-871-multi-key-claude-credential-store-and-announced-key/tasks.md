# Tasks: Multi-key Claude credential store and announced key rollover (MG-871)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/key-ring.md, quickstart.md
**Tests**: required (test-first); each named test is written before the code it guards and fails before it.

## Phase 1: Setup

- [X] T001 Create tests/r6/multikey/multikey.cmake (included from tests/CMakeLists.txt) registering core.r6_multikey_rollover, core.r6_multikey_caps, core.r6_multikey_no_resend (mg_core_tests runner, program r6_multikey_check, modes rollover|caps|no_resend, PASS_REGULAR_EXPRESSION "r6_multikey_check: OK <mode>") and governance.r6_multikey_redaction (Qt runner, program r6_multikey_redaction_check, only with MIDIGENESIS_BUILD_QT)

## Phase 2: Foundational

- [X] T002 Declare the Qt-free API of contracts/key-ring.md in include/midigenesis/ai/key_ring.h: constants (`kMaxRingKeys = 5`, `kDefaultKeyCapMicros = 200000000`, `kCombinedCapMicros = 491711733`), `RingKey` (label "1..32 of `A-Za-z0-9._-`, not starting with `sk-`"; cap_micros "1..200000000 (above only with owner override)"), `KeyRingLedger`, `RolloverRecord`, `RolloverTrigger`, `RolloverDecision`, `KeyVault`, `KeyRingSession`, `KeyRolloverProvider`
- [X] T003 Implement label validation, ledger mutators (addKey, removeKey, setCap, clearExhausted), JSON round trip with `keyring.ledger_corrupt` refusals and atomic load/save in src/ai/key_ring.cpp

## Phase 3: User Story 1 - Announced rollover (P1)

**Independent test**: core.r6_multikey_rollover

- [X] T004 [US1] Write mode `rollover` of tests/r6/multikey/multikey_check.cpp: preflight cap rollover k1->k2 before sending; credit-exhausted refusal marks k1 exhausted, rolls to k2, request not resent; 429, timeout, network, overload, server error: no rollover, no record; each rollover = 1 notice + 1 ledger record + 1 journal event `provider.key_rollover` in a MemoryWorkspaceStore; record fields (from, to, reason, spent per key, time); missing-credential key skipped with a notice
- [X] T005 [US1] Implement `decideRollover` and `KeyRingSession` (reserve, settle, rollover, stop, notices, persist-before-send) in src/ai/key_ring.cpp
- [X] T006 [US1] Implement `KeyRolloverProvider::send` (preflight worst case from preflightEstimate, at most one inner call, settlement by failure class) in src/ai/key_ring.cpp
- [X] T007 [US1] Implement `ws::appendKeyRolloverEvent` in include/midigenesis/workspace/key_rollover_journal.h and src/workspace/key_rollover_journal.cpp

## Phase 4: User Story 2 - Caps and combined cap (P1)

**Independent test**: core.r6_multikey_caps

- [X] T008 [US2] Write mode `caps` of tests/r6/multikey/multikey_check.cpp: default cap 200 USD; cap above default refused without override; cap <= 0 refused; sixth key and duplicate label refused; combined cap stop with offline notice and spend <= 491.711733 USD; all keys exhausted stop; save/load round trip equal; damaged file refused; removed key spend still counts; removing the active key -> next key with a `key_removed` record; `KeyRingSession::removeKey(label, KeyVault&)` deletes the credential first and keeps the spend (fake in-memory vault); ledger write failure -> nothing sent
- [X] T009 [US2] Complete cap and stop handling in src/ai/key_ring.cpp until mode `caps` passes

## Phase 5: User Story 3 - No automatic resend (P1)

**Independent test**: core.r6_multikey_no_resend

- [X] T010 [US3] Write mode `no_resend` of tests/r6/multikey/multikey_check.cpp: delivered-without-answer double: 1 call, outcome uncertain, worst case stays reserved, no rollover; uncertain then credit refusal then a new request: calls == requests started
- [X] T011 [US3] Ensure the settlement table of plan Design 4 in src/ai/key_ring.cpp until mode `no_resend` passes

## Phase 6: User Story 4 - Secure storage and redaction (P1)

**Independent test**: test_credentials_multikey, governance.r6_multikey_redaction

- [X] T012 [P] [US4] Write tests/qt/test_credentials_multikey.cpp: three fake keys under `MidiGenesis/test/<uuid>/ring/`, read back per label, remove one, invalid shapes refused, nothing outside the test prefix touched, cleanup verified; ring credential source follows the active label
- [X] T013 [US4] Implement `CredentialKeyVault`, `makeKeyRingCredentialSource`, `defaultKeyRingLedgerPath` in include/midigenesis/qt/key_ring_vault.h and src/qt/key_ring_vault.cpp
- [X] T014 [US4] Add `ProviderChainOptions::keyRing` and layer `key_ring` (Claude only; refused with accounts) in include/midigenesis/qt/provider_factory.h and src/qt/provider_factory.cpp
- [X] T015 [US4] Write tests/r6/multikey/multikey_redaction_check.cpp: planted fake keys through rollover, credit refusal, uncertain and stop with a SQLite workspace journal; scan ledger file, workspace events, notices, failure texts and a portable archive export for every planted key and every 8-character run of one; write the scan summary; 0 hits

## Phase 7: Polish

- [X] T016 Re-run `cmake --preset windows-msvc-ninja`; build agent-ninja-release; test-count check `ctest -N -R "^(core\.r6_multikey_rollover|core\.r6_multikey_caps|core\.r6_multikey_no_resend|test_credentials_multikey|governance\.r6_multikey_redaction)$"` = 5; run them
- [X] T017 Write evidence under .autonomy/evidence/MG-871/ (named-tests.log with command, exit code, log sha256, revision; redaction-scan.json); checklist count 0

## Dependencies

Phase 1-2 before all stories; US1 before US2/US3 (shared session code); US4 T013-T015 after US1. T012 is parallel to US1-US3.

## Implementation strategy

MVP = US1 + US2 (policy and caps); then US3, then US4 wiring and redaction proof.
