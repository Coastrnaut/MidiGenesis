# Data model: MG-1153

## Usage row (usage file, tab-separated, UTF-8, LF or CRLF)

| Column | Type | Rule |
|---|---|---|
| request_id | text | non-empty, unique in the file |
| lane | text | must be on the ended-lanes list |
| bound_version | text | non-empty |
| e_micro_usd | uint64 | decimal digits only |
| input, cache_read, cache_write_5m, cache_write_1h, output | uint64 or `-` | decimal digits only; no sign, no point |
| size_tier, service_tier, priority_tier, batch_tier | text or `-` | value checked against `allowed_tiers` |
| fees | `none`, `-` or `name:count;name:count` | count uint64; names checked against `fees` |

Row states: compared-pass, compared-fail (bound or check (i)), excluded (no reported usage). A row that breaks a rule
refuses the whole input.

## Dated price table (`mg.token_bound.prices/1`, JSON)

`schema`, `dated`, `input_micro_usd_per_mtok`, `output_micro_usd_per_mtok`, `allowed_usage_classes`, `allowed_tiers`,
`fees`. Strict: unknown or missing keys refuse (5, `token_bound.prices_invalid`).

## Ended-lanes list (tab-separated)

Header `lane<TAB>end_record_sha256`; one line per lane; sha256 64 lowercase hex; duplicate lanes refused.

## Bound report (`mg.token_bound.report/1`, canonical JSON)

- `label`: "scale reference, not tuning"
- `field_list`: the 14 column names in order
- `inputs`: `{usage, prices, ended_lanes}` each `{name, sha256}` (base name only)
- `prices_dated`, `bound_versions` (sorted distinct values)
- `rows`: per compared or excluded row `{request_id, lane, e_micro_usd, b_ue_micro_usd, margin_micro_usd, status,
  reasons}`; margin is signed (int64, checked); excluded rows carry `status: "no_reported_usage"` and no numbers
- `min_margin`: `{margin_micro_usd, request_id}` over compared rows (null when none compared)
- `counts`: `{rows, compared, passed, failed, excluded_no_usage}`
- `result`: `pass` or `fail`

Relations: each usage row references one ended lane; each non-zero class, tier value and fee references the price
table.
