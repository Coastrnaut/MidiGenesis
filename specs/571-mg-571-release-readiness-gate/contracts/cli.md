# CLI contract: scripts/release_readiness.py

```
python -I scripts/release_readiness.py verify [--root DIR]
python -I scripts/release_readiness.py write  [--root DIR]
python -I scripts/release_readiness.py check  [--root DIR]
```

- verify: prints one line per area `area <key>: <status> (...)`, owner-pending lines, findings, errors, then
  `release readiness: <verdict>; release: HOLD (OD-4)`. Exit 0, or 1 on integrity errors, 2 on missing input.
- write: writes `docs/release/release-readiness.json` and `.md`; exit 0 (2 on missing input).
- check: `release readiness report: OK` or `STALE ...` (exit 1).
- Never: network access, build, tag, release, ledger write.
