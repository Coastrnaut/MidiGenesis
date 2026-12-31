# Contract: `mg_evidence spend-reconcile`

```text
mg_evidence spend-reconcile --journal JOURNAL.jsonl --usage USAGE.tsv --tariff TARIFF.json --policy POLICY.json
    --policy-sha256 HEX --provider-total TOTALS.json --manifest MANIFEST.json --out REPORT.json [--json]
```

Offline and read-only except `--out`. No network, no provider call, no lock on the journal, no write beside any input.
Never reserves, sends, resends, retries or switches provider or key.

## Exit codes (MG-1023 table)

0 reconciled; 5 mismatch (report written; stderr names every finding with its request or lane); 7 input refused (no
report); 2 usage; 3 io; 1 internal error only.

## Order of checks

1. Arguments (2, `evidence.usage.argument`).
2. Sealed paths (7, `spend_reconcile.forbidden_path`): any given path whose lower-cased text contains `holdout`,
   `bin-root`, `freeze` or `reserve-build`; no file is opened first.
   Then `--out` against the six inputs (7, `spend_reconcile.out_is_input`, naming the option): the same file under any
   spelling or link, a file with the same bytes, or a pair that the system can't tell apart. The hidden file `.<name>.tmp` beside `--out` is compared
   too. Nothing is written.
3. Read inputs (3, `evidence.io.read`).
4. Policy hash equals `--policy-sha256` (7, `spend.policy_unregistered`); policy, tariff, provider-total and manifest
   strict parse (7, `spend_reconcile.<file>_invalid`, naming the field).
5. Journal header (7, `journal.header_invalid`); usage header and rows as token-bound steps 6-7
   (7, `spend_reconcile.usage_invalid`, naming row and column).
6. Reconcile; overflow (7, `spend_reconcile.overflow`, naming the request).
7. Write the report (3, `evidence.io.write`; also when `--out` is a folder or a locked file).
8. Exit 0 when every request and lane reconciles and no finding exists; else 5.

## Amounts

```text
billed            = ceil(batch_factor * sum_c ceil(count_c * rate_c / 1e6)) + fees      c in input, cache_read,
                                                                                         cache_write_5m, cache_write_1h, output
uncached_equiv    = sum_{c in input side} ceil(count_c * rate_input / 1e6) + ceil(output * rate_output / 1e6) + fees
base              = billed classes before the batch factor   (cached: billed_rates)
                  | uncached_equiv classes                   (cached: uncached)
expected_booking  = ceil(batch_factor * base) + fees         (batch tier priced as discounted and batch: discounted)
                  | base + fees                              (no batch tier, or batch: undiscounted)
                  | worst_micros                             (unanswered)
difference        = booked - expected_booking
lane difference   = provider_total - round_half_up(billed_total, unit_micros)
```

## Report

Schema `mg.spend_reconcile/1` as in [data-model.md](../data-model.md); canonical JSON; written on exit 0 and 5 only;
byte-identical for identical inputs.
