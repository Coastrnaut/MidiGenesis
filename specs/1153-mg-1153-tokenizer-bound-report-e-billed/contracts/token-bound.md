# Contract: `mg_evidence token-bound --check`

```text
mg_evidence token-bound --check --in USAGE.tsv --prices PRICES.json --ended-lanes LANES.tsv --out REPORT.json [--json]
```

Read-only except `--out`. No network, no provider call, no option that writes a bound, price table or setting. The
command has no other mode; without `--check` it exits 2.

## Exit codes (MG-1023 table)

0 pass; 5 fail (row failure or all-excluded file, report written); 7 refusal (every input refusal below, no
report; the error code tells them apart); 2 usage; 3 io; 1 internal error only.

## Order of checks

1. Arguments (2, `evidence.usage.argument`).
2. Forbidden paths (7, `token_bound.forbidden_path`): any given path whose lower-cased text contains `holdout`,
   `bin-root`, `freeze` or `reserve-build`. No file is opened first.
3. Read the three inputs (3, `evidence.io.read`).
4. Price table strict parse (7, `token_bound.prices_invalid`).
5. Ended-lanes list parse (7, `token_bound.lanes_invalid`).
6. Usage header: exactly the 14 columns of [data-model.md](../data-model.md) in order. Extra column
   (7, `token_bound.extra_column`, names it), missing column (7, `token_bound.missing_column`, names it).
7. Rows: none (7, `token_bound.no_rows`); wrong field count, empty or duplicate request id, negative, signed,
   non-integer or over-long count (7, `token_bound.bad_value`, names row and column); partial `-` usage
   (7, `token_bound.partial_usage`); lane not on the list (7, `token_bound.lane_not_ended`, names row and lane).
8. Per compared row: check (i), then B_ue with checked arithmetic; an overflow refuses the input
   (7, `token_bound.overflow`, names the row). Refusals in steps 1-8 write no report.
9. Write the report (3, `evidence.io.write` on failure).
10. Exit 0 when every compared row passes; else exit 5 with code `token_bound.row_fail` (some row has E < B_ue) or
    `token_bound.class_unpriced` (check (i) failed and no bound failure); the message lists every failing request id
    with its reason (`bound: E=<e> B_ue=<b> margin=<m>` or `class: <name>`).

A file with zero compared rows (all excluded) exits 5 with `token_bound.none_compared`: an all-excluded file is never a
pass.

## B_ue

```text
B_ue = sum_{c in input, cache_read, cache_write_5m, cache_write_1h} ceil(count_c * input_micro_usd_per_mtok / 1e6)
     + ceil(output * output_micro_usd_per_mtok / 1e6)
     + sum_{fee items} count * fees[name]
margin = E - B_ue   (signed; pass when margin >= 0)
```

## Price table example

```json
{"schema": "mg.token_bound.prices/1", "dated": "2026-12-01",
 "input_micro_usd_per_mtok": 15000000, "output_micro_usd_per_mtok": 75000000,
 "allowed_usage_classes": ["input", "cache_read", "cache_write_5m", "output"],
 "allowed_tiers": {"size_tier": ["standard"], "service_tier": ["standard"], "priority_tier": ["none"],
                   "batch_tier": ["none"]},
 "fees": {"web_search": 10000}}
```

## Report

Schema `mg.token_bound.report/1` as in [data-model.md](../data-model.md); canonical JSON; written on exit 0 and 5 only.
The `--json` envelope result carries `result`, `counts`, `min_margin` and the report's sha256.
