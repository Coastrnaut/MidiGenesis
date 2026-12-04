# Quickstart: MG-644

1. `python -I scripts/ledger.py validate` -> `ledger valid` (643 records; MG-644..MG-827 planned).
2. `python -I scripts/ledger.py extend --round 6 --check-manifest` -> `manifest up to date (184 records)`.
3. `python -I scripts/round6_migration_check.py check` -> `round6 migration: OK (pre-extend)`.
4. `python -I scripts/round5_migration_check.py check` -> `round5 migration: OK (extended)`.
5. Simulated extend: `python -I tests/scripts/test_ledger_extend_round6.py` (643 -> 827 on a copy, validate on the copy, second run refused).
6. `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` -> 100% pass.
7. Lead, after merge: `python scripts/ledger.py extend --round 6 --dry-run`, `python scripts/ledger.py extend --round 6`, `python -I scripts/ledger.py validate`, `python -I scripts/feature_evidence.py`, `python scripts/ledger.py owner-review --write`, `python -I scripts/round6_migration_check.py check` -> `OK (extended)`.
