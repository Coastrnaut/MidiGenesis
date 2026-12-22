# Data model: MG-1353

## Lane cell (existing, `mg.evidence.lane_cell/1`, MG-1220; read only)

`cell_id` (text, non-empty), `brief_id` (text), `row`, `seed`, `order`, `attempt` (integers), `settings` (object),
`backend` (`api`|`cli`), `mock` (bool). This feature adds an optional `key_label` (text) on rerun specs; a cell without
it takes the old route (rerun refuses `no_key_map`).

## Attempt outcome (`mg.evidence.lane_outcome/1`, new; `cells/<safe cell id>/attempt-<N>.outcome.json`, create-only)

| field | type | rule |
|---|---|---|
| schema | text | `mg.evidence.lane_outcome/1` |
| lane, cell_id | text | from options / cell |
| attempt | int 1..99 | from the cell file |
| key_label | text or null | `--key-label`; null = unknown (old route) |
| backend | `api`/`cli` | from the cell |
| rc | int | `--rc` |
| tokens | int ≥ 0 | sum of input + output tokens over the wire log's result lines |
| outcome | `ok`/`failed`/`spend_refusal`/`rate_limit`/`uncertain` | R2; first decisive line wins: spend refusal, rate limit, then rc 0 → ok, a dispatch without result → uncertain, else failed |
| note | text | `local_cap`, `uncertain`, `zero_token` or "" |
| pinned_model, served_models | text, array of text | `--pinned-model`; distinct `response_model` values of answered results |
| wrong_model | bool or null | true when any served model differs from pinned; null when no pinned model given |
| mock | bool | from the attempt's `result.json` `mock` (absent = false) |
| wire_sha256 | hex | sha256 of the wire log bytes read |
| utc | text | `--now` or now |

Never holds a prompt, answer, failure message, request id, credential or absolute path.

## Lane log lines (append; existing `word key=value` format)

- `cell_outcome cell=<id> attempt=<n> key_label=<k> rc=<n> tokens=<n> outcome=<class>`
- `lane_stop reason=zero_token_streak count=<n>` / `lane_stop reason=no_next_key cell=<id>`
- `streak_clear reason=<one word code>`
- `key_fence key_label=<k> lane=<lane> ledger=<label>`
- `cell_rerun cell=<id> attempt=<n> key_label=<k>`

## Lane key map (`mg.evidence.lane_keys/1`, operator-written `lane-keys.json`)

`{"schema":..., "lanes":[{"lane":"ring","keys":["key-3","key-5"],"ledger":"frozen"},{"lane":"P1","keys":["key-4"],"ledger":"p1"}]}`.
Rules: lane names unique; a key label in at most one lane; a ledger label in at most one lane (one writer per ledger).

## Key fence (`mg.evidence.key_fence/1`, one line each in `key-fences.jsonl`, append-only)

`key_label`, `lane`, `ledger` (the owner's ledger label), `reason` (≤ 200 chars, one line), `utc`. A later fence of the
same key to another lane is refused.

## Resume entry (output only)

`cell_id`, `action` (`run`|`rerun`|`double_halt`|`done`), `next_attempt`, `last_outcome`.

## State transitions of one cell

not started → (record) ok | failed (done) ; → spend_refusal → (rerun on next key) attempt N+1 → … ; spend_refusal twice
→ double_halt (reported); rate_limit → same key later (no rerun spec; resume lists `rerun` on the same key);
uncertain → done as failed (never resent automatically).
