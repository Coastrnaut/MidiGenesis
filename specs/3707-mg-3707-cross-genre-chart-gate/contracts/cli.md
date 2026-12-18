# Contract: `studio range gate | coverage | agree` and the target guard (MG-3707)

Offline, songless studio commands; studio envelope JSON on stdout.

## coverage

```
studio range coverage --profile range-<genre> --statistics STATS --values VALUES.tsv --out COVERAGE.json [--overwrite]
```

VALUES.tsv (MidiGenesis-tmp): per-file metric values with fold. Output: the `coverage` block (data-model.md).

## agree

```
studio range agree --profile range-<genre> --picks PICKS.tsv --picks-sha256 HEX --key KEY.tsv --scored TABLE.tsv
                   --screen SCREEN.json [--pairs PAIRS.tsv] [--retest RETEST.tsv] --out AGREEMENT.json [--overwrite]
```

Refuses (exit 6, `range.picks_unsealed`) when the picks file's sha256 differs from `--picks-sha256`.

## gate

```
studio range gate --profile range-<genre> --set funk200=VARIANTS.tsv,TABLE.tsv --set industrial96=... --set lakh0=...
                  --coverage COVERAGE.json [--agreement AGREEMENT.json] --out GATE.json [--overwrite]
```

All three sets are required. Without `--agreement` the record says `pending`. Output: `mg.range_gate/1`.

## Target guard

Every guarded path (research.md R5) refuses an ungated range profile before any work, exit 6 on the CLI and a tool error
on MCP: `range.not_gated: range-<genre>-v4 (sha256 <hex>) has no passing MG-3707 gate record (state: none|fail|pending|
sha_mismatch); it is description only`.

## Exit codes

| Exit | Code | When |
|---|---|---|
| 0 | - | written |
| 2 | studio.usage.range | missing or bad option, a set missing |
| 3 | studio.io.range | unreadable input, unwritable output |
| 5 | range.table, range.pins, range.picks_key | malformed table, pins mismatch, picks/key mismatch (names the item number) |
| 6 | range.picks_unsealed, range.not_gated | refusal |
| 7 | studio.output.exists | output exists without --overwrite |
