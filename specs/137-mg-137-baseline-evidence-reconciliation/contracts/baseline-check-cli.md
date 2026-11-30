# Contract: scripts/baseline_check.py

```
python -I scripts/baseline_check.py freeze [--snapshot REV] [--force]   # write the frozen digest from REV
python -I scripts/baseline_check.py check [--ledger PATH] [--digest PATH] [--no-git]
python -I scripts/baseline_check.py report [--check-stale]               # write/verify docs/round2-baseline.md + reconciliation.json
```
Exit codes: 0 ok; 1 integrity failure (differences, missing or mismatched evidence) or stale report; 2 usage/IO error.
Output: one line per problem `HISTORY <ID> <field>` / `EVIDENCE-MISSING <path>` / `EVIDENCE-HASH <path>`, then a summary line.
