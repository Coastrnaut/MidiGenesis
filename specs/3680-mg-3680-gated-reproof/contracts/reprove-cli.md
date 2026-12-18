# Contract: `midigenesis factory reprove`

```
midigenesis factory reprove --plan FILE --out DIR [--json]
```

- Reads the plan (`mg.factory.reprove.plan/1`, data-model.md); writes `DIR/reprove.json` (`mg.factory.reprove/1`).
- DIR must not exist and must not lie inside a song folder of the plan.
- stdout: one line per result `reprove ITEM[ attempt N] reproved|quarantined CODES`, then `reprove: R reproved, Q
  quarantined, S build splits -> DIR/reprove.json`; with `--json` the report instead.
- Exit: 0 every result reproved; 5 any quarantined; 2 usage (`factory.usage`); 3 input or output failure (`factory.io`,
  `factory.holdout_path`).
- No model call, network connection or child process; no file is written outside DIR.
