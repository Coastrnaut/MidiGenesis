# Tasks: Same-cell retry on an authorized key after a confirmed credit rejection (MG-1321)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cell-retry.md

**Test regex (targeted run)**: `^(backlog\.cap_0035\.ac0[1-3]_[a-z_]+|cli\.cap_0035_keys_retry|core\.r6_multikey_[a-z_]+|governance\.r6_multikey_redaction|cli\.r6_studio_keys(_redaction|_import)?|governance\.(interface_index|r6_test_honesty))$`

Operator part (never an agent): authorizing real keys for retries, running paid lanes, resolving real uncertain attempts.
Every task uses mock providers and planted ledgers in test temp folders; no task contacts a provider or uses a real key.

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1321-mg-1321-privacy-provider-evaluation-harmony-operator-create/RESUME.md

## Phase 2: Foundational (ledger fields, blocks all stories)

- [ ] T002 Add `RetryAuthorization {label, authorizedAt, revokedAt, by}` and `CellAttempt {cell, attempt, key, requestSha256, outcome, code, at, mock, resolved}` to `KeyRingLedger` in include/midigenesis/ai/key_ring.h; outcome enum "`answered` | `credit_rejected` | `refused` | `uncertain` | `cancelled`", resolved outcome "answered|not_billed", by "`person`" only
- [ ] T003 Read and write the optional arrays `retry_authorizations` and `cell_attempts` in `ledgerToJson`/`ledgerFromJson` of src/ai/keys/key_ring.cpp, written only when not empty (the MG-3528 `terms` pattern at key_ring.cpp:263) so a ledger without them is saved with the same bytes; cell "1..128 chars `A-Za-z0-9._:-`" else `keyring.retry_cell`; request_sha256 64 lower-case hex; attempts capped at kMaxRolloverRecords (`keyring.log_full`, nothing sent)
- [ ] T004 Add `KeyRingSession::authorizeRetry(label, actor)`, `revokeRetry(label, actor)`, `resolveAttempt(cell, attempt, outcome, actor)` and `recordAttempt(CellAttempt)` in include/midigenesis/ai/key_ring.h and src/ai/keys/key_ring.cpp: actor other than person → `keyring.not_permitted`; unknown label → `keyring.unknown_label`; resolve only an unresolved `uncertain` or `cancelled` attempt, set once; each persists via `saveKeyRingLedger` before returning and emits a notice (`retry_authorized`, `retry_revoked`, `attempt_resolved`)

## Phase 3: User Story 1 - confirmed credit rejection retries the same cell (P1)

**Independent test**: `backlog.cap_0035.ac01_confirmed_credit_rejection_same_cell`

- [ ] T005 [US1] Create include/midigenesis/ai/cell_retry.h and src/ai/keys/cell_retry.cpp: `requestContentHash(const StructuredRequest&)` (SHA-256 of a canonical JSON of model, system, turns, output schema, tools, max tokens, temperature and other settings; in memory only), `isConfirmedCreditRejection(const ProviderFailure&, usage)` (SpendLimit, httpStatus >= 400, no tokens reported, code not `keyring.*`; research R1), and `decideCellRetry(...)` returning Retry{key} or Stop{code} per data-model.md (bound "1 + min(2, authorized keys other than attempt 1's key)")
- [ ] T006 [US1] Implement `CellRetryRunner::send(cell, request)` in src/ai/keys/cell_retry.cpp around `KeyRolloverProvider` (key_ring.cpp:753): refuse `keyring.retry_uncertain` when the cell has an unresolved `uncertain` or `cancelled` attempt; send attempt n through the decorator; record a `CellAttempt` per attempt with the request hash; on a confirmed credit rejection read the ring's new active key (the decorator already called `creditExhausted`) and resend the same request object only when `decideCellRetry` says Retry; refuse `keyring.retry_changed` if the hash differs; emit `retry` and `retry_stop` notices
- [ ] T007 [US1] Create tests/core_standalone/cell_retry_check.cpp with mode `ac01`: a mock provider (isMock true) planted to answer SpendLimit/400/no usage on key A and to answer on B; ring A,B,C with B,C authorized and terms set; expect 2 attempt entries (A credit_rejected, B answered), equal request_sha256, 1 rollover, `retry` notice; sub-case B also rejects → attempt 3 on C; sub-case no authorizations → 1 attempt, no resend (old route); sub-case a ledger without the new arrays round-trips byte-identical; sub-case 100 seeded runs (1 to 5 keys, 0 to 4 authorized, random rejections) never exceed the bound (SC-004); prints `backlog.cap_0035.ac01_confirmed_credit_rejection_same_cell: OK`
- [ ] T008 [US1] Register `backlog.cap_0035.ac01_confirmed_credit_rejection_same_cell` in tests/privacy_provider.cmake (mg_test_program(mg_core_tests cell_retry_check core_standalone/cell_retry_check.cpp), PASS_REGULAR_EXPRESSION "<name>: OK", TIMEOUT 300); add all three names (T008, T009, T012) to tests/governance/gate_core_step/core-step-dropped-tests.tsv, which lists the backlog tests

## Phase 4: User Story 2 - only an explicitly authorized, eligible key (P1)

**Independent test**: `backlog.cap_0035.ac02_authorized_eligible_key_only`

- [ ] T009 [US2] Add mode `ac02` to tests/core_standalone/cell_retry_check.cpp: next key unauthorized → `keyring.retry_not_authorized` naming it, 0 resends; authorized but no terms → `keyring.retry_ineligible` (terms); authorized but remaining below worst case → `keyring.retry_ineligible` (cap); credential missing → `keyring.retry_ineligible` (credential); `authorizeRetry` with actor role/agent → `keyring.not_permitted`; register `backlog.cap_0035.ac02_authorized_eligible_key_only` in tests/privacy_provider.cmake
- [ ] T010 [US2] Add the CLI rows `keys retry-authorize`, `keys retry-revoke` and `keys resolve-attempt` (each requires `--i-authorize`; without it `studio.usage.params`, nothing recorded) and the optional `retry_authorizations`/`cell_attempts` fields of `keys list` to src/cli/studio/studio_keys.cpp (pattern of `keys terms` at studio_keys.cpp:561), per contracts/cell-retry.md; labels, hashes, codes and times only
- [ ] T011 [US2] Add mode `retry` to tests/cli/studio/keys/keys_cli_check.cpp and register `cli.cap_0035_keys_retry` in tests/cli/studio/keys/keys.cmake (pattern of `cli.r6_studio_keys`): authorize/revoke/resolve on a planted ledger in the test's temp folder, refusal without `--i-authorize`, `keys list` shows the fields and no key text

## Phase 5: User Story 3 - ambiguous disconnect never retried or replayed (P1)

**Independent test**: `backlog.cap_0035.ac03_replay_after_ambiguous_disconnect`

- [ ] T012 [US3] Add mode `ac03` to tests/core_standalone/cell_retry_check.cpp: planted Network (disconnect after send), Timeout, Overloaded, ServerError and RateLimited failures on A; expect 0 resends, 0 rollovers, active key A, the worst case still reserved for uncertain classes, attempt outcome `uncertain` (or `refused` for RateLimited, which does not block a later send); a planted Cancelled failure is recorded `cancelled` and blocks a replay the same way; a planted replay `send` of the same cell → `keyring.retry_uncertain` with 0 inner calls; after `resolveAttempt(..., not_billed, person)` a new send is attempt 2 with its own entry; register `backlog.cap_0035.ac03_replay_after_ambiguous_disconnect` in tests/privacy_provider.cmake

## Phase 6: Polish

- [ ] T013 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for the three new CLI rows with the existing interface-index generator, and run `governance.interface_index`
- [ ] T014 Build (agent-ninja-release through the build token) and run the targeted test regex at the top through the test token; record results in RESUME.md
- [ ] T015 Update RESUME.md with the splits (keys panel GUI in src/gui/keys_panel.cpp, lane-driver adoption) for the lead

## Dependencies

T002 → T003 → T004 → (T005 → T006 → T007 → T008) → T009 → T010 → T011 → T012 → T013 → T014 → T015.
US2 and US3 test modes reuse the US1 runner; T010/T011 (CLI) depend only on T004 and can run beside T005-T008 [different files].

## Parallel examples

- T010 (src/cli/studio/studio_keys.cpp) beside T005/T006 (src/ai/keys/cell_retry.cpp) after T004.

## Implementation strategy

MVP is US1 (T001-T008); then US2 and US3 add their planted modes; the CLI rows and the interface index close the feature.

## Phase 7: Convergence

- [ ] T016 Implement and register every task T001-T015 (nothing exists at 8d6b3e0d23: no cell_retry.h/.cpp, no ledger fields, no keys retry CLI rows, no cap_0035 tests), per FR-001..FR-011 and SC-001..SC-005 (missing)

## Gate 4c review (2026-12-25)

- T001-T016 stay open: not implemented (converge.md: 16 gaps).
