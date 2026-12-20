# Data model: Append-only attempt ledger per stage (MG-2092)

## Attempt event (one line of `attempts-ledger.jsonl`, schema `mg.evidence.attempt/1`)

| Field | Type | Rule |
|---|---|---|
| schema | text | `mg.evidence.attempt/1` |
| stage | text | 1-120 characters |
| cell | text | 1-200 characters |
| attempt | integer | 1 to 99 |
| status | text | started, ok, failed, spend_refusal, rate_limit, announced, not_run |
| backend | text | api, cli or none |
| note | text | at most 500 characters, one line (may be empty) |
| utc | text | `--now` or the clock, `YYYY-MM-DDTHH:MM:SSZ` |

Keys in that order, compact JSON, LF.

## Ledger rules

- Unique (cell, attempt, status).
- For one cell, attempt never goes below the highest already written.
- Lines are never changed or removed.

## List result (`mg.evidence.attempt_ledger/1`)

`{"path": ..., "events": [event...], "count": n}`.
