# CLI contract: MG-644

## `python scripts/ledger.py extend --round 6 [--dry-run] [--baseline-rev REV] [--manifest P] [--write-manifest | --check-manifest]`

- `--write-manifest`: writes docs/lab/engineering/rounds/round6/ledger-append.json; prints `wrote <path> (184 records)`; exit 0; exit 1 with `REFUSED ...` on plan or id-map problems.
- `--check-manifest`: `manifest up to date (184 records)` exit 0, or `STALE ...` exit 1.
- default/--dry-run: refusals print `REFUSED <problem>` and `extend refused (N problem(s)); nothing written`, exit 1; success prints `extended round 6: 184 records appended (MG-644..MG-827); 643 prior records unchanged` (dry run: `dry run: would append 184 records ...`), exit 0.
- `--round 7` (unsupported): stderr `extend: only --round 4 or 5 or 6 is supported (got 7)`, exit 2.

## `python -I scripts/round6_migration_check.py check [--ledger P] [--manifest P] [--id-map P] [--proposal P] [--experiments P] [--plans R1 R2 R3 R4 R5 ACTIVE] [--round6-plan P] [--round5-source P | --round5-source-rev REV] [--baseline-ledger P] [--no-validators]`

- Prints info lines, `allowed:` lines, `FAIL: <problem>` lines; last line `round6 migration: OK (pre-extend|extended) (<s>s)` exit 0, or `round6 migration: FAILED (N problem(s))` exit 1; unreadable input or unavailable git revision exit 2.
