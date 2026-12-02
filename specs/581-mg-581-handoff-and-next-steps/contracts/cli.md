# CLI contract: scripts/handoff_check.py

```
python -I scripts/handoff_check.py [--root DIR]    # "handoff: OK (...)" or "ERROR H<n> ..." lines; "info: ..." lines
python -I scripts/handoff_check.py --self-test     # "handoff selftest: all N defects detected"
```

Exit 0 OK, 1 violations, 2 missing input. Offline, read-only.
