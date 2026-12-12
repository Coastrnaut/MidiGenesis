# Contract: `mg_evidence f0b4-receipt`

```text
mg_evidence f0b4-receipt --mock --domain FILE --ceiling-micro-usd N --price-table FILE
                         --study-binary FILE --census FILE --out PATH
                         [--protected-root DIR]... [--quiet-marker FILE] [--now-utc ISO8601] [--json]
```

Schema id of the printed result and the receipt: `mg.evidence.f0b4-receipt/1`.

| Option | Required | Meaning |
|---|---|---|
| `--mock` | yes | the only supported mode; absent -> usage (exit 2, `f0b4.mock_required`) |
| `--domain` | yes | committed domain file (`mg.f0b4.domain/1`) |
| `--ceiling-micro-usd` | yes | C, positive integer micro-USD; anything else -> usage (exit 2, `f0b4.ceiling_format`) |
| `--price-table` | yes | MG-1127 dated price table, passed to every child |
| `--study-binary` | yes | `mg_real_run` of the study build; its sha256 is recorded |
| `--census` | yes | MG-1145 census document for that binary |
| `--out` | yes | new receipt file; an existing file -> refused (exit 7, `f0b4.out_exists`) |
| `--protected-root` | no, repeatable | added to the roots listed in the marker file and the sibling `protected-roots.txt`; any input or `--out` inside a root -> refused (exit 7, `f0b4.protected_path`) |
| `--quiet-marker` | no | test override of the quiet-window marker path; default `<main checkout>/.claude/worktrees/build-tokens/quiet-window`; `protected-roots.txt` is read from the same folder |
| `--now-utc` | no | fixed `run_utc` (tests) |

## Order of checks (nothing runs and nothing is written before all pass)

1. options (usage, exit 2); 2. quiet marker present -> refused (`f0b4.quiet_window`); 3. protected roots (marker file,
`protected-roots.txt`, `--protected-root`); 4. `--out` absent;
5. domain schema, arms, denominator 40, ids; 6. domain, scripts and scale source committed and unmodified
(`f0b4.domain_uncommitted`, `f0b4.domain_modified`); 7. census names the study-binary sha256 (`f0b4.census_binary`);
8. run 80 children; any child timeout, unreadable result, label other than `mock`, or spy count other than 0 ->
`f0b4.child_result` / `f0b4.spy_nonzero` (exit 7, no receipt); 9. G1 and write the receipt.

## Exit codes (canonical table, MG-1023)

| Code | Meaning | Receipt |
|---|---|---|
| 0 | G1 pass in both arms | written |
| 5 | G1 fail in at least one arm; diagnostic `f0b4.g1_fail` names each failing arm and its count | written |
| 2 | usage | none |
| 3 | io (read or write failure) | none |
| 7 | refused (codes above) | none |

## Guarantees

No key file is opened, no provider is built, no ledger, spend or journal file is opened, nothing is committed or
pushed; children get `--mock yes` and no key or authorization option. Stdout carries the result object (`--json`) or a
short text summary: per-arm counts and the verdict.
