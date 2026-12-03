# CLI contracts: MG-612

## `python scripts/ledger.py extend --round 5 [--dry-run] [--baseline-rev REV] [--manifest PATH]`
Target ledger: `MG_LEDGER_PATH` or `.autonomy/ledger.json`.
- exit 0, writes: `extended round 5: 32 records appended (MG-612..MG-643); 611 prior records unchanged`
- exit 0, `--dry-run`: `dry run: would append 32 records (MG-612..MG-643); nothing written`
- exit 1, nothing written: `REFUSED <reason>` lines then `extend refused (N problem(s)); nothing written`. Reasons as
  MG-582 plus `round5 already declared`, `prior ledger is not MG-001..MG-611`, `round4 is not declared`.
- `--round 4` unchanged; any other round exits 2.

`extend --round 5 --write-manifest | --check-manifest [--manifest PATH]`: write or verify `docs/round5/ledger-append.json`.

## `python scripts/ledger.py amend-round4 ID`
Additionally refused (exit 1) once `round5` is declared.

## `python -I scripts/round5_migration_check.py check [options]`
Options: `--ledger`, `--manifest`, `--plans R1 R2 R3 R4 ACTIVE`, `--round5-plan`, `--round4-source P`,
`--round4-source-rev REV`, `--baseline-ledger P`, `--no-validators`.
Last line `round5 migration: OK (pre-extend|extended) (Ns)` exit 0; `round5 migration: FAILED (N problem[s])` exit 1;
unreadable input or missing git revision exit 2.

## `python -I scripts/round4_migration_check.py check [--plans R1 R2 R3 R4]`
Unchanged output; R4 defaults to the Round 4 archive when present. Records after MG-611 are accepted (info line)
only when the ledger declares `round5`.

## `python -I scripts/final_reconcile.py verify`
With `round5`: `scope: MG-001..MG-643 (ledger round5: 611 + 32)`, rounds 1..5. Without: `planned (not in the ledger
yet): MG-612..MG-643 (32)`; round 4 row plan `docs/archive/autocreator-round4.md`.
