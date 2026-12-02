# CLI contracts: MG-582

## `python scripts/ledger.py extend --round 4 [--dry-run] [--baseline-rev REV] [--manifest PATH]`
Target ledger: `MG_LEDGER_PATH` or `.autonomy/ledger.json`.
- exit 0, writes: `extended round 4: 29 records appended (MG-582..MG-610); 581 prior records unchanged`
- exit 0, `--dry-run`: `dry run: would append 29 records (MG-582..MG-610); nothing written`
- exit 1, nothing written: one or more `REFUSED <reason>` lines, then `extend refused (N problem(s))`.
  Reasons include `round4 already declared`, `MG-xxx already in the ledger`, `prior ledger is not MG-001..MG-581`,
  `repository ledger has uncommitted changes`, `MG-xxx ... duplicate/missing/out of order`, `MG-xxx predecessor ... unknown/not earlier`,
  `MG-xxx has no dependency line`, `MG-xxx differs from manifest (fields)`, `manifest <field> ...`, `MG-xxx: prior record would change`, validator errors.
- Only `--round 4` is supported (exit 2 otherwise).

`python scripts/ledger.py extend --round 4 --write-manifest | --check-manifest [--manifest PATH]`: write the manifest
from the plan, or exit 1 with `STALE` when it differs. Never touches the ledger.

## `python scripts/ledger.py validate`
Unchanged output format; scope rule message `feature IDs must be exactly MG-001..MG-<declared> in order`;
`plan defines N IDs but the ledger declares M` when M > N.

## `python -I scripts/round4_migration_check.py check [options]`
Options: `--ledger`, `--manifest`, `--plans R1 R2 R3 ACTIVE`, `--round4-plan`, `--round3-source P`, `--baseline-ledger P`, `--no-validators`.
Output: info lines, `allowed:` lines, `FAIL:` lines; last line `round4 migration: OK (pre-extend|extended) (Ns)` exit 0,
`round4 migration: FAILED (N problem[s])` exit 1; unreadable input or missing git revision exit 2.

## `python -I scripts/round3_migration_check.py check [--plans R1 R2 R3]`
Unchanged output; plans are the three archives.

## `python -I scripts/speckit_feature.py MG-XXX`
Ledger record, else plan entry; unknown ID exit 2.

## `python -I scripts/final_reconcile.py verify`
With `round4`: `scope: MG-001..MG-610 (ledger round4: 581 + 29)`, rounds 1..4 lines. Without: unchanged plus
`planned (not in the ledger yet): MG-582..MG-610 (29)`.
