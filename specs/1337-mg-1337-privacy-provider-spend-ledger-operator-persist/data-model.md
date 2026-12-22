# Data model: Per-request cost records (MG-1337)

## TokenCount

| Field | Type | Rule |
|-------|------|------|
| `value` | int64, optional | absent when `origin` is `missing`; never 0 in place of absent |
| `origin` | `reported` \| `estimated` \| `missing` | `reported` only for values read from the endpoint's usage (`TokenUsage.reported` true); preflight figures are `estimated` |

Classes: `input`, `cache_read`, `cache_write_5m`, `cache_write_1h`, `output`, `reasoning`. `cache_write_5m` is
`cacheCreationInputTokens - cacheCreation1hInputTokens`; `reasoning` is present only when the provider gave a reasoning
breakdown (MG-1293 flag), otherwise `missing`.

## SpendRecord (`mg.spend_record/1`, one JSON object per line)

| Field | Type | Rule |
|-------|------|------|
| `schema` | string | `mg.spend_record/1` |
| `kind` | `opening` \| `request` | first line of a file is `opening`; all others `request` |
| `request` | string | `<run>-<n>`, n counting from 1 in send order; unique in the file |
| `task` | string | driver's cell label + `/` + role; 1..96 printable characters |
| `role` | string | `StructuredRequest.role` (0..32 characters) |
| `key` | string | key label from `keyRingLastUsedLabel()`; `""` without a ring |
| `lane` | string | share name of the driver |
| `attempt` | int >= 1 | the budget's retry index + 1 |
| `model` | string | model id sent |
| `mock` | bool | true when the inner provider is a mock; then every amount is 0 |
| `outcome` | `charged_reported` \| `charged_worst` \| `held_unresolved` \| `released` \| `unpriced` \| `refused_unsent` | from `spendCharge()`; `refused_unsent` when nothing was sent |
| `truncated` | bool | stop reason `max_tokens` |
| `tokens` | object of TokenCount by class | see above |
| `worst_micros` | int64 | reserved worst case (0 for `refused_unsent`) |
| `booked_micros` | int64 | reported price, or worst case for `charged_worst`, `held_unresolved`, `unpriced`; 0 for `released`, `refused_unsent` |
| `billed_micros` | int64, optional | present only when every reported class is priced and every count is `reported` |
| `uncached_equivalent_micros` | int64, optional | every input-side count at the input rate plus output at the output rate; absent if a needed count is `missing` |
| `tariff_sha256` | string | hash of the canonical tariff JSON used |
| `failure` | string | failure code or `""`; never a message |

The `opening` line holds `schema`, `kind`, `lane`, `tariff_sha256` and `keys[]` with each key's `label`,
`spent_micros` and `reserved_micros` at the start of the run (from `KeyRingLedger`).

## SpendCharge

`{kind, micros}` with `kind` one of the outcomes above (without `refused_unsent`, which the recorder decides from
"not sent"). Transitions: a `held_unresolved` record is final in the file; a later resolution of that request is a
separate journal or ring event and is not rewritten into the record.

## TaskSummary (`spendByTask`)

Per task: `calls`, `refused_calls`, token totals by class with a `missing` count, `booked_micros`, `billed_micros`
(absent if any call's billed is absent, with `billed_missing` count). Run: `attempted_tasks` (every task with at least
one record), totals, and per-task `{total, denominator, quotient_half_up}` for booked, billed, uncached-equivalent,
input and output tokens.

## KeyReconciliation (`reconcileKeyRecords`)

Per key: `ring_spent_delta` (ledger spent minus opening spent), `records_settled` (sum of `booked_micros` of
`charged_reported`, `charged_worst`, `unpriced`), `ring_reserved` (ledger reserved minus opening reserved),
`records_held` (sum of `worst_micros` of `held_unresolved`), `rollovers` (count of ring rollover records naming the key
in the run's time span), `difference_micros` for each pair. `match` is true only when every difference is 0.

## SpendSummary (`mg.spend_summary/1`)

`{schema, records_sha256, tasks: TaskSummary, keys: KeyReconciliation | null}`; written once at the end of a run.

## Validation rules

- Amount arithmetic: checked 64-bit; an overflow refuses the record (`spend_record.overflow`) and the driver marks the
  request uncertain and stops sending.
- Counts are >= 0; a negative reported count refuses the record (`spend_record.negative_count`).
- Reading a file refuses an unknown schema, a duplicate `request`, a missing `opening` line or an unknown field value,
  naming the line number; no field is guessed.
