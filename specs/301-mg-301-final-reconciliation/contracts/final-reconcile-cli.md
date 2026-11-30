# CLI contract: scripts/final_reconcile.py

```
python -I scripts/final_reconcile.py verify [--root DIR] [--require-complete]
python -I scripts/final_reconcile.py write  [--root DIR]
python -I scripts/final_reconcile.py check  [--root DIR]
```

| Command | Exit 0 | Exit 1 | Last line |
|---|---|---|---|
| verify | no errors (and complete when `--require-complete`) | errors, or incomplete with `--require-complete` | `final reconciliation: <result>` |
| write | report written | - | `wrote docs/release/final-reconciliation.{json,md}` |
| check | committed report matches, revision is an ancestor of HEAD, no later attribution | otherwise | `final reconciliation report: OK` / `STALE ...` |

Exit 2: usage error or unreadable/missing ledger or plan (message names the file). Never contacts a network,
never creates tags, never writes outside `docs/release/`.
