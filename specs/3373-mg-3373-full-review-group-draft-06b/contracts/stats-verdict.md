# Contract: `studio stats verdict`

```
midigenesis studio stats verdict --params '{"pairs": [{"id": "s1", "a": 0.4, "b": 0.6}, ...], "expected": [...],
  "mode": "arms" | "before_after", "alpha": 0.05}' --json
midigenesis studio stats verdict --params '{"ranks": {"x": [...], "y": [...]}}' --json
```

- Output `result`: `verdict` (data-model.md ComparisonVerdict) or `agreement` (RankAgreement).
- Exit 0 for every verdict, `undefined` included. Exit 2 for usage: both or neither of `pairs` and `ranks`, an unknown key,
  a non-number value, a duplicate id, alpha outside (0, 1), or a bad mode.
- Read-only, offline, no song needed.
