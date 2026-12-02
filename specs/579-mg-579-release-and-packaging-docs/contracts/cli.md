# CLI contract: scripts/release_docs_check.py

```
python -I scripts/release_docs_check.py [--root DIR]     # "release docs: OK (...)" or one "ERROR ..." line per violation
python -I scripts/release_docs_check.py --self-test      # "release docs selftest: all N defects detected"
```

Exit codes: 0 OK, 1 violations, 2 missing input. No network; read-only.
