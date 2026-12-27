# Contract: aisong dry-run bounds and `dry-compare` (MG-1378 AC-2)

## Dry-run bounds

`mg_real_run aisong ... --dry-run yes` keeps every existing field of each cell in `dry-run.json` and adds `bounds`
(data-model.md). Per request number n (0-based) of a cell with first input F, output limit M:
`input_tokens = F + n*(M + 4096)`, `output_tokens = M`, `reservation_micros` = the request's worst case in whole
micro-USD rounded up (input and cache-write rates on the input, output rate on M). Nothing is sent; the existing
`real.dry_run_send` check is unchanged.

## dry-compare

```text
mg_real_run dry-compare --dry DIR --run DIR [--out FILE]
```

Strict option row (no common options, no authorization, share, key, chain or provider). Reads `<dry>/dry-run.json`,
`<run>/result.json` and `<run>/wire.jsonl`; writes only `--out` (default: prints to stdout).

| exit | code | when |
|---|---|---|
| 0 | - | comparison written |
| 2 | `real.usage` | unknown or missing option |
| 3 | `real.compare_read` | a file, or a line of `wire.jsonl`, cannot be read or parsed |
| 7 | `real.compare_mismatch` | identities differ (command, brief_hash, seed, provider, model, max_tokens, plan_max_tokens, max_calls) |
| 7 | `real.compare_not_mock` | the run is not a mock run (no `mock_adapter_calls`, or a real provider route) |

Output `mg.real.dry_compare/1` (data-model.md). Marks: a request with reported usage is `within` when both its input
and output are at most its request-number bound, else `over`; a request beyond the stage's request count is `over`; a
request without reported usage is `missing`. A stage is `within: false` with an `over` request, else `"missing"` while a
request has no usage, else `true`. The output never contains the keys `charged`, `charged_usd`, `spent`,
`billed` or `cost_usd`.
