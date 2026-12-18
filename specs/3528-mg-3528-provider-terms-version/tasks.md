# Tasks: Paid-run records name the version of the provider's terms (MG-3528)

**Input**: spec.md, plan.md, data-model.md, contracts/keys-terms.md

## Phase 1: Core (blocking)

- [x] T001 Add KeyTerms, RingKey::terms, validateKeyTerms and setKeyTerms to include/midigenesis/ai/key_ring.h and src/ai/keys/key_ring.cpp (FR-001, FR-004)
- [x] T002 Write `terms` only when set in ledgerToJson and accept the optional closed object in ledgerFromJson (FR-002)
- [x] T003 Add terms (object or null) to keyRingView (FR-005)

## Phase 2: User Story 2 - refusal (P1)

- [x] T004 [US2] Refuse KeyRingSession::preflight with keyring.terms_missing on the key it would reserve on, before any change (FR-006, FR-007)
- [x] T005 [US2] Tests in tests/ai/multikey/multikey_check.cpp: refusal on stay and on rollover with the fix text, unchanged ledger, success after terms; record terms in the existing rig setup (SC-001, SC-004)

## Phase 3: User Story 1 - recording (P1)

- [x] T006 [US1] KeyRingSession::recordTerms (persisted) and the `studio keys terms` row in src/cli/studio/studio_keys.cpp; keys list schema gains terms (FR-003, FR-005)
- [x] T007 [US1] Tests: terms round trip, key-shaped and invalid values refused without echo, unknown label (SC-003); CLI case in tests/cli/studio/keys

## Phase 4: User Story 3 - old ledgers (P2)

- [x] T008 [US3] Test: a pre-feature ledger loads and saves byte-identically; malformed terms is ledger_corrupt (SC-002)

## Phase 5: Polish

- [x] T009 Parity map, catalog/MCP goldens, docs/cli/README.md row; fix other tests that preflight a key ring (record terms in their setup)
- [x] T010 Targeted tests green (multikey, keys, studio catalogs, parity, CLI docs, touched areas): 117 + 47 targeted tests; the `keys terms` CLI case is the catalog example (unknown label), run by cli.r6_studio_catalog_sufficiency
