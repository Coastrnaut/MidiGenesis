# Tasks: One carried-over attempt after a confirmed credit refusal (MG-1377)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/carryover.md

**Test regex (targeted run)**: `^backlog\.cap_0091\.|^core\.r6_multikey_` (add
`^governance\.(r6_multikey_redaction|r6_test_honesty)$` in the Qt build)

New test names: `backlog.cap_0091.ac01_credit_refusal_one_subsequent_key`, `backlog.cap_0091.ac02_timeout_never_replays`,
`backlog.cap_0091.ac03_integer_accounting_matches`. No new CLI command or MCP tool (interface index unchanged).

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1377-mg-1377-privacy-provider-spend-ledger-system-persist/RESUME.md Waived by amendments/001.md (ruling 573).

## Phase 2: Foundational

- [X] T002 Add `struct Carryover {id, requestSha256, from, to, refusedAt, releasedMicros, state ("open"|"used"), usedAt, reservedMicros, outcome (""|charged|released|uncertain|spend_refused), chargedMicros}` (all amounts `std::int64_t` >= 0), `inline constexpr std::size_t kMaxCarryoverRecords = 10'000`, and `std::vector<Carryover> carryovers` in `KeyRingLedger`, with contract comments, in include/midigenesis/ai/key_ring.h
- [X] T003 Write the optional top-level `carryovers` array only when not empty in `ledgerToJson`, and accept the closed field set with or without it in `ledgerFromJson` (id `co-<n>` unique; `request_sha256` 64 lowercase hex; `from`/`to` labels present in `keys`; state and outcome from the enums; amounts integers >= 0; else `keyring.ledger_corrupt`, ledger unchanged) in src/ai/keys/key_ring.cpp
- [X] T004 Add `carryovers[]` rows `{id, from, to, state, refused_at, used_at, released_usd, reserved_usd, charged_usd, outcome}` to `keyRingView` only when the ledger has any (no request hash in the view) in src/ai/keys/key_ring.cpp

## Phase 3: User Story 1 - a refused request is carried to the next key exactly once (P1)

**Independent test**: `backlog.cap_0091.ac01_credit_refusal_one_subsequent_key`

- [ ] T005 [US1] Add `Status creditExhausted(const std::string& label, const std::string& requestSha256, std::int64_t worstMicros, bool confirmedUnprocessed)` and `std::optional<Carryover> openCarryover(const std::string& requestSha256) const` to `KeyRingSession`, and `StructuredResponse sendCarryover(const StructuredRequest& req, const std::string& carryoverId)` to `KeyRolloverProvider`, in include/midigenesis/ai/key_ring.h
- [ ] T006 [US1] In the new `creditExhausted` overload, append one `open` carry-over in the same `mutateAndPersist` as the `credit_exhausted` rollover record only when `confirmedUnprocessed`, the decision is `Rollover` and no carry-over (open or used) with the same `request_sha256` exists (FR-008); refuse a full list with `keyring.carryover_full` (announced, rollover kept); emit one `carryover_open` notice (the rollover record to the journal sink is unchanged); the two-argument `creditExhausted(label)` keeps its MG-871 behaviour, in src/ai/keys/key_ring.cpp
- [ ] T007 [US1] In `KeyRolloverProvider::send`, compute `requestHash(req)` (include/midigenesis/ai/audit.h) and `confirmedUnprocessed = !resp.usage.reported && keyRingCostWithoutUsage(resp.failure) == KeyRingCost::Release`, call the new overload for `spend_limit` failures, and append the sentence naming the carry-over id and target key to the failure message (kind and code unchanged) in src/ai/keys/key_ring.cpp
- [ ] T008 [US1] Implement `sendCarryover`: the `send` preflight refusals (`keyring.unreservable`, `keyring.hard_stop`, `keyring.ledger_unsaved`), then under the session lock `keyring.carryover_none`, `keyring.carryover_mismatch`, `keyring.carryover_used`, `keyring.carryover_key` (target not active, removed, exhausted, no credential, no terms, or cannot cover the worst case); then one persisted write reserving the worst case on `to` and setting `state = used`, `used_at`, `reserved_micros` (`keyring.ledger_write` on failure, nothing sent); exactly one inner call; `settle` by the amendment 001 table; one persisted write of `outcome` and `charged_micros`; a `spend_limit` failure calls the two-argument `creditExhausted` (no further carry-over) in src/ai/keys/key_ring.cpp
- [ ] T009 [US1] Write case `ac01` of tests/ai/multikey/keyring_carryover_check.cpp: counting mock (HTTP 400 `spend_limit`, no usage, on key A; then an answer on B), fake labels and in-memory persist; assert the carry-over stored with the rollover, two calls in all, `keyring.carryover_used` on three further tries, `keyring.carryover_mismatch` for another request, `keyring.carryover_key` after the target key is removed in a second ring; a plain `send` of the same request refused for credit again on B stores no second carry-over; the `keyRingView` `carryovers[]` row has the documented fields and no request hash; a last-key ring stops (`all_keys_exhausted`) with no carry-over; a ledger planted with 10 000 records refuses with `keyring.carryover_full` while the rollover still happens; prints `keyring_carryover_check: OK ac01`

## Phase 4: User Story 2 - a timeout is never replayed (P1)

**Independent test**: `backlog.cap_0091.ac02_timeout_never_replays`

- [X] T010 [US2] Write case `ac02` of tests/ai/multikey/keyring_carryover_check.cpp: for each uncertain kind (timeout, network, cancelled, server_error, overloaded, malformed_response) one call, worst case held on A, no rollover, no carry-over, `keyring.carryover_none` for the request's identity, mock count 1; a `spend_limit` failure without an HTTP error status rolls over but stores no carry-over; prints `keyring_carryover_check: OK ac02`

## Phase 5: User Story 3 - the amounts match an independent count (P2)

**Independent test**: `backlog.cap_0091.ac03_integer_accounting_matches`

- [ ] T011 [US3] Write case `ac03` of tests/ai/multikey/keyring_carryover_check.cpp: planted prices and token counts, the test's own whole-number oracle (no product cost or rounding helper), the ledger saved to a temp file and reloaded with `loadKeyRingLedger`; per key spent/reserved and per carry-over released/reserved/charged equal the oracle for (a) attempt 2 answered with usage and (b) attempt 2 timing out (worst case held on B, outcome `uncertain`); an MG-871 ledger without carry-overs loads and saves byte-identically; prints `keyring_carryover_check: OK ac03`
- [X] T012 [US3] Register program `keyring_carryover_check` (mg_core_tests, links mg_core, `mg_apply_flags`) and the three tests with `PASS_REGULAR_EXPRESSION "keyring_carryover_check: OK acNN"` and `TIMEOUT 300`, each with its own temp folder argument, in tests/privacy_provider.cmake

## Phase 6: Polish

- [X] T013 Add a row per new test to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the gate's core filter drops it (check with the core list at implement time)
- [x] T014 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6271, 6272, 6273 and core.r6_multikey_* nos. 4511-4517 Passed; note: the record is that report) Run the targeted regex through the test token and record the results in RESUME.md; confirm `core.r6_multikey_*` unchanged and passing
- [x] T015 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: there is no RESUME.md) Remove RESUME.md before hand-back in specs/1377-mg-1377-privacy-provider-spend-ledger-system-persist/RESUME.md

## Dependencies

T002 -> T003 -> T004; T002 -> T005 -> T006 -> T007 -> T008 -> T009; T008 -> T010, T011; T009..T011 -> T012 -> T013 -> T014 -> T015.
US2 and US3 need the US1 code (T005..T008) but not its test.

## Parallel examples

- T009, T010 and T011 are cases in one file: write them in sequence; T012 can be written beside them.

## Implementation strategy

MVP is US1 (T002..T009, T012); US2 adds only a test; US3 adds the accounting test and the old-ledger byte check.

## Phase 7: Convergence

- [ ] T016 (waits for the owner) Build the second attempt on the outer provider chain, so that the consent gate, a booked budget and the key-ring checks all run before it, and prove each refusal with 0 calls. Stop the program after the used mark and restart: nothing is sent twice. Per FR-004 to FR-006 and SC-001 (missing)
- [ ] T017 (wording waits for the owner) Name the carry-over id in the refusal message and announce a stored carry-over, per FR-002 and FR-011 (partial)
- [x] T018 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: src/ai/keys/key_ring.cpp:1444; keyring_carryover_check.cpp ac01 part 4; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 6271 Passed) Say that the carry-over list is full (`carryover_full` notice, src/ai/keys/key_ring.cpp), per FR-011 (partial)
- [x] T019 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: keys_cli_check.cpp:381-391, key_shape_commands_check.cpp:137-147, the documented result at cli-reference.md:246; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: cli.r6_studio_keys no. 4535 Passed) Run `studio keys list --json` on a ledger with a carry-over in a test, and add `carryovers` to the command's documented result, per FR-012 (partial)
- [x] T020 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: spec FR-003, research.md:15, contracts/carryover.md:11 and 54, data-model.md:8) Name request hash version 2 (ruling R168) as the identity in the spec, research, contract and data model, per FR-003 (contradicts)
- [x] T021 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: ac03 parts 1b and 4; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 6273 Passed) Compare a ledger file written by the program before carry-overs with the bytes this version saves, and test a price with an input part, per SC-003 and SC-004 (partial)
