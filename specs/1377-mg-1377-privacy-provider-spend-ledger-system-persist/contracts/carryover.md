# Contract: key-ring carry-over (MG-1377)

Extends specs/871-mg-871-multi-key-claude-credential-store-and-announced-key/contracts/key-ring.md. Qt-free, offline,
never throws.

## Storing (inside `KeyRolloverProvider::send`)

After the one inner call of `send` fails with kind `spend_limit`:

1. `settle` as today (amendment 001 table).
2. `creditExhausted(label, identity, worst, confirmedUnprocessed)` with `identity = requestHash(req, 2)` and
   `confirmedUnprocessed = !resp.usage.reported && keyRingCostWithoutUsage(resp.failure) == KeyRingCost::Release`.
   In the same `mutateAndPersist` as the rollover record it appends one `open` carry-over when all hold:
   `confirmedUnprocessed`, the decision is `Rollover` (a target key exists), and no carry-over (open or used) with the
   same `request_sha256` exists (FR-008). A full list returns `keyring.carryover_full` with one `carryover_full` notice
   (the number of entries, no label, no hash); the rollover is still written and nothing is sent again.
3. The returned failure keeps the provider's kind, code and message.
4. Not built, the wording waits for the owner: the carry-over id in the message and one `carryover_open` notice (labels,
   id, released amount).

The two-argument `creditExhausted(label)` keeps its MG-871 behaviour (no carry-over) for every other caller.

## Looking up

`std::optional<Carryover> KeyRingSession::openCarryover(const std::string& requestSha256) const` returns the open
carry-over for that identity, if any.

## Using (not built; waits for the owner's decision)

The caller sends the same request again through the **outermost** provider of its chain with
`StructuredRequest::carryoverId = <id>` (in no request hash and no request body). The key ring has no send call of its own
for a carry-over. So these run first, in this order, as for every send: the outer policy layers, the persistent budget
(which books the worst case), the consent gate, and then the key ring. A refusal by any of them leaves the carry-over
`open`, reserves nothing on a key and makes 0 calls. A retry layer that sends the same request again gets
`keyring.carryover_used`.

The consent gate and the persistent budget are optional layers of a chain. The key ring therefore refuses every request with
a carry-over id (`keyring.carryover_chain`, 0 calls) unless the chain builder has told it that both layers stand outside it;
a ring used alone never accepts one.

Required tests when it is built: the refusal of a ring used alone and of a chain without one of the two layers; without consent, and with a budget that cannot book the worst case, 0 calls and the
carry-over still `open`; through the whole chain with both, exactly one call; a stop after the used mark and a restart, 0
further calls.

Refusals of the ring before any call (failure kind `spend_limit`, nothing reserved, nothing sent, inner call count unchanged):

| code | when |
|---|---|
| `keyring.unreservable` | the worst case is unknown (as `send`) |
| `keyring.hard_stop` | a real inner provider at or after the hard stop (as `send`) |
| `keyring.ledger_unsaved` | an earlier write failed (as `send`) |
| `keyring.carryover_chain` | the chain has no consent gate or no persistent budget outside the ring |
| `keyring.carryover_none` | no carry-over with this id |
| `keyring.carryover_mismatch` | `requestHash(req, 2)` differs from the carry-over's `request_sha256` |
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
