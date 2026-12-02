# CLI contract: scripts/final_reconcile.py (unchanged commands)

```
python -I scripts/final_reconcile.py verify [--require-complete] [--root DIR]
python -I scripts/final_reconcile.py write [--root DIR]
python -I scripts/final_reconcile.py check [--root DIR]
```

- Last line of verify: `final reconciliation: complete|incomplete|fail` (CTest regex unchanged).
- Extended scope prints `scope: MG-001..MG-581 (ledger round3 301 + 280)` and per-round lines.
- Exit codes unchanged: 0, 1 (integrity error, or incomplete with `--require-complete`, or stale on check), 2 (input).
