# Tasks: MG-169 Secure API credentials

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/credentials-api.md, quickstart.md
**Tests**: required (constitution §V): tests written and seen failing before `credentials.h` exists.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-169/` for the red-phase log and gate evidence

## Phase 2: Foundational tests (red first)

- [X] T002 Write `tests/qt/test_credentials.cpp` (unique targets `MidiGenesis/test/<uuid>`, fake keys `sk-ant-test-<uuid>-notreal`, cleanup in `cleanupTestCase` with a final read check): (a) invalid-key table: empty, spaces only, 5 chars, 600 chars, embedded space, tab, non-ASCII -> `cred.empty`, `cred.empty`, `cred.too_short`, `cred.too_long`, `cred.bad_chars` x3; trimming of surrounding whitespace (FR-003, SC-002); (b) round trip, overwrite, delete, read-after-delete empty, delete-again returns false without error (FR-002, SC-004); (c) invalid key never stored and not echoed in the error (FR-003); (d) store -> Claude request to a 127.0.0.1 mock carries `Bearer <key>`; delete -> next request fails `credential_missing` with no new connection (FR-004, SC-003); (e) dev override: ignored by default, used with opt-in, malformed value ignored (FR-005); (f) redaction of explicit secrets, `sk-ant-` tokens, `Bearer` and `x-api-key` forms, unchanged plain text (FR-006); (g) Claude failure from an echoing 401 mock contains `[REDACTED]` and not the key (FR-006, SC-001); (h) plaintext scan: network settings written to a temp settings file plus a stored key -> 0 files contain the key; source-tree guard over `src/` for settings keys holding API keys (FR-001, SC-001)
- [X] T003 Build Debug and record the failing output to `.autonomy/evidence/MG-169/red-phase-build.log`

## Phase 3: User Story 1 - Store my API key safely (P1) MVP

- [X] T004 [US1] Create `include/midigenesis/qt/credentials.h` and `src/qt/credentials.cpp`: `validateApiKey` ("trimmed; printable ASCII 0x21-0x7E; length 20 to 512"), `CredentialStore`, `WindowsCredentialStore` (CRED_TYPE_GENERIC, CRED_PERSIST_LOCAL_MACHINE, SecureZeroMemory on buffers, CredFree) (FR-001, FR-003, FR-007)
- [X] T005 [US1] Link `Advapi32` to `mg_qtsupport` in `src/qt/CMakeLists.txt` on WIN32

## Phase 4: User Story 2 - Remove or replace my key (P1)

- [X] T006 [US2] `remove()` returns false for ERROR_NOT_FOUND and a typed error otherwise; `makeCredentialSource` re-reads on every call so deletion takes effect immediately (FR-002, FR-004)

## Phase 5: User Story 3 - Invalid keys are rejected (P1)

- [X] T007 [US3] `write()` validates before touching the store; error messages never include the value (FR-003)

## Phase 6: User Story 5 - Redacted diagnostics (P1)

- [X] T008 [US5] Implement `redactSecrets` in `src/qt/credentials.cpp`; in `src/qt/claude.cpp` pass every failure message and request id through `redactSecrets(..., {key})` (FR-006)

## Phase 7: User Story 4 - Developer override (P2)

- [X] T009 [US4] `makeCredentialSource` honours `MIDIGENESIS_DEV_ANTHROPIC_API_KEY` only when `allowDevEnvironmentOverride` is true and the value validates (FR-005)

## Phase 8: Polish

- [X] T010 Flip T10's first mitigation in `docs/security/threat-register.json` to `implemented` citing `test_credentials::roundTripAndDeleteInCredentialManager`, `test_credentials::secretNeverPersistedInPlaintext`, `test_credentials::claudeFailureTextIsRedacted`; regenerate `docs/security/threat-model.md` with `python -I scripts/threat_check.py --write`; `python -I scripts/threat_check.py` clean (FR-008)
- [X] T011 Docs: credentials paragraph in `docs/security.md`
- [X] T012 Run `test_credentials`, `test_claude_messages`, `governance.threat_model*` until green; confirm no `MidiGenesis/test/` entries remain (`cmdkey /list`)
- [X] T013 Commit `feat(mg-169): ...`; native gates (Debug, Release, core) on the clean tree; record evidence

## Dependencies

T001 -> T002 -> T003 (red) -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013.

## Parallel example

T010 (register) and T011 (docs) edit different files and can proceed together after T009.

## Implementation Strategy

MVP = US1 (validated storage). US2/US3/US5 complete the P1 safety scope; US4 is the dev convenience.

## Phase 9: Convergence

- [X] T014 Add `malformedStoredValueIsIgnored` to `tests/qt/test_credentials.cpp`: write a generic credential with an invalid blob directly through CredWriteW under a unique target and assert `makeCredentialSource` returns no key and origin None, then delete it per Spec Edge Cases (partial)
- [X] T015 Assert in `redactionCoversKeysAndHeaders` that secrets shorter than 4 characters are not used as redaction patterns per Spec Edge Cases (partial)

## Phase 10: Key-file amendment (owner decision 2026-11-30)

- [X] T016 Core parser, masking, upsert, precedence, account pool and failover decorator in `include/midigenesis/ai/keyfile.h` / `src/ai/keyfile.cpp` (FR-009..FR-011, FR-013)
- [X] T017 Session secret registry in `privacy.h`/`privacy.cpp`; `redactSecrets` and `makeCredentialSource` apply/register it (FR-012)
- [X] T018 Qt key-file access and account-aware credential source in `include/midigenesis/qt/keyfile.h` / `src/qt/keyfile.cpp`
- [X] T019 Per-account ledger attribution (`AttemptRecord::account`, `BudgetLedger::perAccount`, `BudgetedProvider::setAccountLabel`)
- [X] T020 Tests: `tests/unit/test_key_accounts.cpp`, `tests/qt/test_key_file.cpp`, `tests/core_standalone/key_accounts_check.cpp` (`core.key_accounts`)
- [X] T021 Hygiene: tracked-file secret scan in `tests/cmake/repo_hygiene_test.cmake`, negative control `tests/cmake/secret_scan_negative_test.cmake` (`policy.secret_scan_negative`) (FR-014)
- [X] T022 Threat register entry for the plaintext key file; `python -I scripts/threat_check.py --write` and check clean
- [X] T023 User guide: key-file setup, precedence and failover policy in `docs/guides/provider-operations.md` and `docs/security.md`
