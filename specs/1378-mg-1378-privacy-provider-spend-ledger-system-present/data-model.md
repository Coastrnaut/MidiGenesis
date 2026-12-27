# Data model: MG-1378

## Attempt record usage (changed, `mg.factory.attempt/1`)

`usage = {reported: bool, input_tokens: int, output_tokens: int}` plus, only when the provider gave a reasoning
breakdown, `reasoning_tokens: int >= 0`. Absent in every record written before this feature.

## SongTokenUsage (new, one per planned cell)

| field (JSON) | type | rule |
|---|---|---|
| `cell` | int | cell number (song) |
| `title` | string | the cell's title from the pool (no brief text) |
| `attempts` | int | attempt folders found |
| `reported` | int | attempts whose `usage.reported` is true and whose record is readable |
| `missing` | int | `attempts - reported` |
| `input_tokens` | object or null | `{sum, attempts, origin: "reported"}`; null when no attempt reported |
| `output_tokens` | object or null | same |
| `reasoning_tokens` | object or null | `{sum, attempts, origin: "reported"}` over attempts with a reported breakdown; null when none |
| `reasoning_missing` | int | attempts without a reasoning breakdown (reported or not) |
| `mean_per_reported_attempt` | object or null | `{input_tokens, output_tokens, denominator}` (integer division rounded down, denominator = `reported`); null when `reported` is 0 |
| `complete` | bool | true only when `missing` is 0 (a song with 0 attempts is complete with null figures) |
| `unreadable` | int[] | attempt numbers whose record could not be read |

Validation: a reported field that is not a whole number >= 0 is counted as missing for that field (the attempt still
counts as reported for the other fields).

## Dry-run bounds (additive block on each aisong dry-run cell, `mg.real.dry_run/1`)

`bounds = {requests: [{n, input_tokens, output_tokens, reservation_micros|null}], total: {input_tokens, output_tokens,
reservation_micros|null}, money_label: "reservation"}`; `reservation_micros` is null with `reservation_reason` when the
price is unknown.

## Comparison (new file, `mg.real.dry_compare/1`)

`{schema, dry: {path_name, identity}, run: {path_name, identity}, stages: [{cell, bound_total, reported_total
{input_tokens, output_tokens, requests_reported, requests_missing}, within: true|false|"missing"}], roles: [{role, requests: [{stage,
n, input_tokens|"missing", output_tokens|"missing", bound {input_tokens, output_tokens}, mark: within|over|missing}]}],
money: {reservation_micros, mock_micros: 0, money_source: "mock"}}`. Identity = command, brief_hash, seed, provider,
model, max_tokens, plan_max_tokens, max_calls. Path names are folder names only, never full paths.
