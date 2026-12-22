# Research: MG-1377 carried-over attempt

## R1 Which spend ledger persists the carry-over

- **Decision**: the MG-871 key-ring ledger (`mg.keyring_ledger/1`).
- **Rationale**: it already owns per-key spend, reservations, the `exhausted` mark and the announced rollover log, and it
  is written in one atomic, write-through save per change (amendment 001 FR-A05). The carry-over links two of its own
  events (a credit refusal on key A, a reservation on key B).
- **Alternatives**: the budget journal `mg.budget_journal/1` (pots, not keys; it books credit refusals at 0 but has no
  key notion); the evidence attempt ledger (`tools/evidence/attempt_ledger.*`, MG-2092/1325: a run-folder log of cells,
  outside mg_core and outside the send path). Both stay unchanged.

## R2 Request identity

- **Decision**: `requestHash(const StructuredRequest&)` (include/midigenesis/ai/audit.h:79): SHA-256 over canonical JSON
  of max tokens, model, schema hash, system and turns.
- **Rationale**: it already identifies a request in every audit record, it carries no text (only a hash) and any change
  of prompt, model or limit changes it.
- **Alternatives**: the caller's cell name (not checkable against the bytes sent); the provider's request id (assigned
  by the provider only after processing; a refused request may have none).

## R3 What "confirmed unprocessed" means

- **Decision**: failure kind `spend_limit` and `keyRingCostWithoutUsage(failure) == KeyRingCost::Release` with no
  reported usage, which by amendment 001 means an HTTP error status of 400 or above.
- **Rationale**: this is the existing, reviewed rule for "the provider refused before billing"; a billing error inside a
  started answer (no HTTP error status) keeps its worst case and is not confirmed.
- **Alternatives**: any `spend_limit` (would let a possibly billed request be replayed).

## R4 Where the second attempt is made

- **Decision**: an explicit `KeyRolloverProvider::sendCarryover(req, carryoverId)`; `send` keeps "one call per send".
- **Rationale**: keeps the MG-871 no-resend rule literal (nothing resends by itself) and makes the second attempt a
  visible caller decision. The lane drivers adopt it in a later id (split).
- **Alternatives**: `send` resending internally on the next key (an automatic resend; rejected by the binding rules);
  matching any later `send` of the same hash (an ordinary repeated request would be blocked or counted wrongly).

## R5 Durability order

- **Decision**: one locked `mutateAndPersist` that checks the carry-over, reserves the worst case on the target key and
  sets `state = used`; only then the inner call; then `settle` and one more persist with attempt 2's outcome.
- **Rationale**: a crash after the first write leaves the carry-over used and the worst case reserved (the safe side,
  exactly as an uncertain request); a crash before it leaves nothing changed and nothing sent.
- **Alternatives**: mark used after the call (a crash could allow a second attempt).

## R6 Format compatibility

- **Decision**: optional top-level `carryovers` array, written only when not empty; `ledgerFromJson` accepts the closed
  field set with or without it (the MG-3528 pattern for `terms`).
- **Rationale**: SC-004 byte identity for every existing ledger; no version bump.
- **Alternatives**: `mg.keyring_ledger/2` (forces a migration of every saved ledger for an optional list).

## R7 Integer accounting

- **Decision**: every carry-over amount is `std::int64_t` micro-USD, the worst case from the existing `worstMicros`
  rounding of `preflightEstimate` and the charge from `chargedMicros`; the test's oracle recomputes them with its own
  integer formula (tokens x micro-USD per million, rounded up), never by calling the product helpers.
- **Rationale**: AC-3 asks for an independent count.
