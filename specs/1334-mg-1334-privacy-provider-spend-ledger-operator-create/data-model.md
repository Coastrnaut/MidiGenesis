# Data Model: MG-1334

## stream.json (`mg.evidence.spend_stream/1`)
| Field | Type | Rule |
|---|---|---|
| schema | string | `mg.evidence.spend_stream/1` |
| lane | string | 1..32 of `[a-z0-9-]`, equals the folder name |
| key | string | key label 1..64, never secret-like (`secretLike`), unique among sibling streams (case-insensitive) |
| ledger | string | `ledger.jsonl` (file name only) |
| run_lock | string | `MidiGenesisSpendStream-<lane>` |
| created_utc | string | ISO-8601 UTC (or `--clock`) |

## cap.json (`mg.evidence.stream_cap/1`)
| Field | Type | Rule |
|---|---|---|
| schema | string | `mg.evidence.stream_cap/1` |
| cap_usd | number | > 0, at most 2 decimal places as given; micros = llround(cap_usd * 1e6) |
| approval | string | 1..400 bytes, non-blank, never secret-like |
| created_utc | string | as above |
Written once; never edited by the tooling.

## ledger.jsonl (`mg.budget_journal/1`, existing format)
- Header: kappa 1/1, globalCapMicros = cap micros, pots {`<lane>`: cap micros}. Created empty by `stream create`.

## Run profile (existing `mg.evidence.run_profile/1`, one optional field)
- `stream` (string, optional): the lane of the stream the run uses; must equal `lane`. Absent → old route.

## Preflight step `stream` (new)
Refusal codes: `stream_unreadable`, `stream_shared_ledger`, `stream_key_mismatch`, `key_fenced`, `over_stream_cap`.
Note: `stream_unregistered`.

## Run lock states
free → held (by one run of the stream) → free (run ends or process exits). Codes on `run`/`run-all`: `stream_busy`,
`stream_lock_unavailable`, `stream_lock_not_held` (entry started with `--stream-held yes` while the lock is free).
