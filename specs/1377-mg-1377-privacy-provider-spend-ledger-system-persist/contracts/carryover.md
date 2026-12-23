# Contract: key-ring carry-over (MG-1377)

Extends specs/871-mg-871-multi-key-claude-credential-store-and-announced-key/contracts/key-ring.md. Qt-free, offline,
never throws.

## Storing (inside `KeyRolloverProvider::send`)

After the one inner call of `send` fails with kind `spend_limit`:

1. `settle` as today (amendment 001 table).
2. `creditExhausted(label, identity, worst, confirmedUnprocessed)` with `identity = requestHash(req)` and
   `confirmedUnprocessed = !resp.usage.reported && keyRingCostWithoutUsage(resp.failure) == KeyRingCost::Release`.
   In the same `mutateAndPersist` as the rollover record it appends one `open` carry-over when all hold:
   `confirmedUnprocessed`, the decision is `Rollover` (a target key exists), and no carry-over (open or used) with the
   same `request_sha256` exists (FR-008). A full list refuses with `keyring.carryover_full` (announced; the rollover still
   happens).
3. The returned failure keeps its kind and code; its message gains: ` A second attempt of this request may be made once
   on key "<to>" as carry-over <id>.`
4. Notices: one `carryover_open` notice (labels, id, released amount).

The two-argument `creditExhausted(label)` keeps its MG-871 behaviour (no carry-over) for every other caller.

## Looking up

`std::optional<Carryover> KeyRingSession::openCarryover(const std::string& requestSha256) const` returns the open
carry-over for that identity, if any.

## Using: `StructuredResponse KeyRolloverProvider::sendCarryover(const StructuredRequest& req, const std::string& id)`

Refusals before any call (failure kind `spend_limit`, nothing reserved, nothing sent, inner call count unchanged):

| code | when |
|---|---|
| `keyring.unreservable` | the worst case is unknown (as `send`) |
| `keyring.hard_stop` | a real inner provider at or after the hard stop (as `send`) |
| `keyring.ledger_unsaved` | an earlier write failed (as `send`) |
| `keyring.carryover_none` | no carry-over with this id |
| `keyring.carryover_mismatch` | `requestHash(req)` differs from the carry-over's `request_sha256` |
| `keyring.carryover_used` | the carry-over is `used` |
| `keyring.carryover_key` | its `to` key is not the active key, is removed or exhausted, lacks a credential, lacks terms, or cannot cover the worst case |
| `keyring.ledger_write` | the reservation and used mark could not be written |

Otherwise, under the session lock in one persisted write: reserve the worst case on `to`, set `state = used`,
`used_at`, `reserved_micros`. Then exactly one inner call; then `settle` by the amendment 001 table; then one persisted
write of `outcome` and `charged_micros`. A `spend_limit` failure of attempt 2 calls `creditExhausted(label)` (two-argument
form): the key is marked and the rollover or stop is announced, and no further carry-over is stored. The answer is always
returned to the caller, even when the last write fails (then `keyring.ledger_unsaved` for every later request, as
amendment 001 FR-A04).

## Ledger JSON

`mg.keyring_ledger/1` top level: `format, combined_cap_micros, active, keys, rollovers` and, only when not empty,
`carryovers` (array of closed objects, see data-model.md). Unchanged ledgers save byte-identically.
