# Data Model: A reply saved before a crash is recovered without a resend (MG-1373)

## Reply receipt (new): `cells/NNN/attempt-K/reply-receipt.json`

| Field | Type | Rule |
|---|---|---|
| `schema` | string | `mg.factory.reply_receipt/1` |
| `run_id` | string, optional | the record's `run_id`; absent when the record has none |
| `cell`, `attempt` | int | the attempt folder's cell number and attempt |
| `request_sha256` | hex | equals the record's `request_sha256` |
| `reply_sha256` | hex | sha256 of `reply.txt` as saved |
| `joined_sha256` | hex, optional | sha256 of `joined.txt` when one was saved |
| `state` | `replied` \| `held` | `held` when the turns could not be joined |
| `route_actual`, `mock` | string, bool | equal to the record's |
| `model_served` | string | as the response named it |
| `usage` | object | `reported`, `input_tokens`, `output_tokens` as received (informational, never settles spend) |
| `written_at`, `written_at_utc` | int, string | time written |

No prompt text, reply text or credential.

## Recovery note (existing `mg.factory.recovery/1`, keys added)

| Field | When | Value |
|---|---|---|
| `spend` | always (new notes) | `unknown_at_bound` |
| `state`, `class`, `code` | adopted | receipt `state`, `ok`, `factory.recovered_from_disk` |
| `reply_sha256` | adopted | the checked reply hash |
| `next_action` | adopted | "the reply was saved before the runner ended; it was checked and kept (not resent)" |
| `state`, `class`, `code` | not adopted | `uncertain`, `uncertain`, `factory.runner_gone` (today) |
| `receipt_refused` | a receipt existed but failed | `receipt_unreadable` \| `run_id` \| `cell` \| `attempt` \| `request_hash` \| `reply_hash` \| `joined_hash` \| `route` |

## States

`sending` record + no note --(open folder, receipt matches)--> note `replied`/`held` (finished)
`sending` record + no note --(open folder, no receipt or refused)--> note `uncertain` (open; `factory rerun` by a person)
Note exists --> unchanged on later openings (idempotent).

## Events (events.log)

`recovered` (state replied/held, code `factory.recovered_from_disk`); `uncertain` (today); `receipt_unsaved` (runner,
state `sending`, code `factory.io`).
