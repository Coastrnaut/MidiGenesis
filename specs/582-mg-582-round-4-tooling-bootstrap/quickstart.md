# Quickstart: MG-582 validation

Pre-extend (current repository, 581 records):

```powershell
python scripts/ledger.py validate                       # ledger valid
python -I scripts/round3_migration_check.py check        # round3 migration: OK
python -I scripts/round4_migration_check.py check        # round4 migration: OK (pre-extend)
python scripts/ledger.py extend --round 4 --check-manifest
python scripts/ledger.py extend --round 4 --dry-run      # would append 29 records
python -I scripts/final_reconcile.py verify              # planned MG-582..MG-610 (29)
ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 6
```

Simulated extend (temporary copy; never the repository ledger):

```powershell
python -I tests/scripts/test_ledger_extend.py            # extend 581 -> 610 on a copy, checkers pass on it
python -I tests/scripts/test_round4_migration.py
```

Lead, on clean main after merging (the only ledger write):

```powershell
python scripts/ledger.py extend --round 4
python -I scripts/feature_evidence.py
python scripts/ledger.py owner-review --write
python -I scripts/round4_migration_check.py check        # round4 migration: OK (extended)
```
