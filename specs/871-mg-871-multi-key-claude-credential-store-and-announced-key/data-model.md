# Data model: MG-871

## RingKey
| field | type | rule |
|---|---|---|
| label | string | 1..32 of `A-Za-z0-9._-`, not starting with `sk-`; unique in the ring (removed keys included) |
| cap_micros | int64 | 1..200000000 (above only with owner override) |
| spent_micros | int64 | >= 0 |
| reserved_micros | int64 | >= 0 (uncertain requests keep their worst case here until resolved; settled requests move to spent) |
| exhausted | bool | set by a credit-exhausted refusal; cleared only by an explicit person action (`clearExhausted`, offered by MG-872 as `keys caps --clear-exhausted`) |
| removed | bool | removed keys keep spend and never become active |

## KeyRingLedger (`mg.keyring_ledger/1`)
`{format, combined_cap_micros, active, keys[], rollovers[]}`; closed objects; unknown fields refused.

## RolloverRecord
`{at (UTC ISO-8601), from, to ("" for a stop), reason, spent: {label: micros}}`; reason in
`key_cap_reached | credit_exhausted | all_keys_exhausted | combined_cap | key_removed`.

## State transitions of the active key
- usable → (preflight cannot cover) → next usable [key_cap_reached] | none [all_keys_exhausted or combined_cap]
- usable → (credit-exhausted refusal) → next usable [credit_exhausted] | none [all_keys_exhausted]
- any → (person removes it) → next usable or none [key_removed]
- none → (person adds a key or raises a cap; MG-872) → that key on the next preflight (recorded as `key_cap_reached`
  only if it moves from a non-empty active; from none no record: the add itself is the person's recorded action)
- A stop record is written once, on the transition to none; later refused requests show the notice but add no record.

## Usable key
not removed, not exhausted, credential present in the vault, and cap_micros - spent_micros - reserved_micros > 0
(preflight additionally needs room for the worst case).
