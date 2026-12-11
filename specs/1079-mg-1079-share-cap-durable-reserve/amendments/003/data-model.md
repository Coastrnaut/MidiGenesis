# Data model: budget journal (`mg.budget_journal/1`)

One UTF-8 file, one JSON object per line, LF endings. Line 1 is the header; every later line is an event.

## Header

| field | type | rule |
|---|---|---|
| `schema` | string | `mg.budget_journal/1` |
| `kappa` | string | rational `num/den`, num >= den > 0 |
| `global_cap_micros` | int | >= 0 |
| `pots` | object | pot name -> cap micros (int >= 0); names are letters, digits, `-`, `_`, `.` |
| `created_utc` | string | ISO time |

## Events (`event` field)

| event | fields | effect |
|---|---|---|
| `opening` | `pot`, `amount_micros` | S += amount (spend recorded before the journal existed) |
| `reserve` | `id`, `pot`, `kind` (`request`/`block`), `block_id` (block), `block_kind` (block), `amount_micros`, `price_table_date`, `price_table_sha256`, `prices` (name -> `num/den`), `utc` | R += amount |
| `dispatch` | `id`, `amount_micros` (worst case moved), `parent` (block id when inside a block), `utc` | R -= amount (own or parent's), H += amount |
| `settle` | `id`, `outcome` (`charged`, `uncertain`, `rate_limited`, `spend_refused`, `not_sent`), `cost_micros`, `key_refused` (true only with `spend_refused`), `utc` | charged: H -= worst, S += cost; uncertain: stays in H; others: H -= worst, cost 0 |
| `release` | `id` (block), `amount_micros`, `utc` | R -= amount (the block's unspent remainder) |

A request reservation that is settled `not_sent` before dispatch releases its R instead. Ids are unique per journal
(`<pot>-<sequence>` assigned by the journal under the lock).

## States per id

none -> reserved (R) -> dispatched (H) -> settled (S or 0); `uncertain` keeps H until a later `settle` with a known
outcome (only one final settlement; a second final one is `journal.already_settled`).

## Read-out

Per pot and global: `S`, `H`, `R`, `cap`, `holds` (kappa(S+H)+R <= cap), plus `quarantined` (count of quarantined
lines in this replay).

## Refusal and error codes

`journal.over_pot`, `journal.over_global`, `journal.headroom`, `journal.overflow`, `journal.invalid`,
`journal.unknown_id`, `journal.already_settled`, `journal.lock_timeout`, `journal.io_open`, `journal.io_write`,
`journal.io_flush`, `journal.disk_full`, `journal.not_found`, `journal.exists`, `journal.header_invalid`,
`journal.quarantined` (warning on open; never silent).
