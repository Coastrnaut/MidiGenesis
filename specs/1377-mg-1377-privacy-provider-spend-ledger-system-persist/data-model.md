# Data model: MG-1377 carry-over

## Carryover (new, in `KeyRingLedger::carryovers`)

| field (JSON) | type | rule |
|---|---|---|
| `id` | string | `co-` + 1-based sequence number in the ledger (`co-1`, `co-2`, ...); unique, never reused |
| `request_sha256` | string | 64 lowercase hex: `requestHash` of the refused request (FR-003) |
| `from` | string | label of the key that refused for credit (attempt 1) |
| `to` | string | label the announced `credit_exhausted` rollover made active (attempt 2's key) |
| `refused_at` | string | UTC `YYYY-MM-DDTHH:MM:SS.mmmZ`, session clock |
| `released_micros` | int >= 0 | attempt 1's worst case, released on `from` (charged 0) |
| `state` | string | `open` or `used` |
| `used_at` | string | UTC; empty while `open` |
| `reserved_micros` | int >= 0 | attempt 2's worst case reserved on `to` before the call; 0 while `open` |
| `outcome` | string | `""` while open or before settlement; then `charged`, `released`, `uncertain` or `spend_refused` |
| `charged_micros` | int >= 0 | attempt 2's charged amount (reported usage priced, or the worst case when charged without usage); 0 otherwise |

Closed object: exactly these fields. At most `kMaxCarryoverRecords` = 10 000 records.

### State transitions

```text
(credit refusal, confirmed unprocessed, rollover to a live key)  ->  open
open  --sendCarryover: identity ok, target active & covers worst, persisted-->  used (outcome "")
used (outcome "") --settle attempt 2-->  used (outcome charged | released | uncertain | spend_refused)
```

No transition leaves `used`; no transition creates a second record for the same `request_sha256` while one exists with
`from` equal to the refused key and the same identity (a credit refusal of attempt 2 itself creates none, FR-008).

## KeyRingLedger (changed)

- gains `std::vector<Carryover> carryovers` (JSON `carryovers`, optional, written only when not empty).
- `ledgerFromJson` accepts the five MG-871 top-level fields, or those five plus `carryovers` (closed in both forms);
  a damaged carry-over (bad id, hash, state, negative amount, unknown label) is `keyring.ledger_corrupt` and the
  ledger is not changed or reset, as for any other damage.

## Key totals (unchanged meaning)

- `spentMicros`, `reservedMicros` per key keep the MG-871 meaning. A carry-over never adds to them by itself: attempt 1's
  release and attempt 2's reservation and settlement go through the existing settle path, so key totals and carry-over
  amounts are two records of the same integer moves (AC-3 compares both with the oracle).

## View (`keyRingView`, `studio keys list --json`)

- gains `carryovers[]` only when the ledger has any: `{id, from, to, state, refused_at, used_at, released_usd,
  reserved_usd, charged_usd, outcome}` (no request hash in the person view: it is not useful to a person and stays in
  the ledger file).
