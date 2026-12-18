# Data model: MG-3528

## KeyTerms (per RingKey, optional)

| Field | JSON | Rule |
|---|---|---|
| version | `version` | 1..200 printable ASCII or UTF-8 text, not blank, not key-shaped |
| source | `source` | same rules (URL or document name) |
| recordedAt | `recorded_at` | UTC text from the session clock, "YYYY-MM-DDTHH:MM:SS.mmmZ" |

Ledger key object: `{label, cap_micros, spent_micros, reserved_micros, exhausted, removed[, terms]}`. `terms` is a closed
object of the three fields; anything else is `keyring.ledger_corrupt`.

View (`keys list`): each key gains `terms` (the object above) when recorded; absent when none.

## State
- no terms -> terms (recordTerms); terms -> newer terms (recordTerms replaces). Removed keys keep terms; no action clears
  them.
