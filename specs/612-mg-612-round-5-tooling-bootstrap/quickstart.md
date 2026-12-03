# Quickstart: MG-612 validation

Pre-extend (current repository, 611 records):

```powershell
python scripts/ledger.py validate                        # ledger valid; MG-612..MG-643 planned
python -I scripts/round4_migration_check.py check         # round4 migration: OK (extended)
python -I scripts/round5_migration_check.py check         # round5 migration: OK (pre-extend)
python scripts/ledger.py extend --round 5 --check-manifest
python scripts/ledger.py extend --round 5 --dry-run       # would append 32 records
python -I scripts/final_reconcile.py check                # committed report current
ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 16
```

Simulated extend (temporary copy only):

```powershell
python -I tests/scripts/test_ledger_extend_round5.py      # 611 -> 643 on a copy, checkers pass on it
python -I tests/scripts/test_round5_migration.py
```

Lead, on clean main after merging (the only ledger write):

```powershell
python scripts/ledger.py extend --round 5
python -I scripts/feature_evidence.py
python scripts/ledger.py owner-review --write
python -I scripts/round5_migration_check.py check         # round5 migration: OK (extended)
python -I scripts/final_reconcile.py write
```
