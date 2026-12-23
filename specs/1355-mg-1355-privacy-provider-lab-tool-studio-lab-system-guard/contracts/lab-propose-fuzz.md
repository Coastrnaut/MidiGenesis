# Contract: `studio lab propose-fuzz` (MG-1355)

```
midigenesis_ws studio lab propose-fuzz [--seed N] [--count N] [--json]
```

- `--seed` default 1355; `--count` cases per route, 1..4096, default 512. Other values: exit 2 `studio.usage`.
- Offline, in process, scripted mocks only; reads and writes no file, starts no program, opens no connection.
- Exit 0: outcome `safe`. Exit 5: `studio.lab.propose_fuzz.unsafe` ("N unsafe, M bypasses: route class index; ..." first
  ten). Exit 7: `studio.lab.propose_fuzz.route_unavailable` (a route could not be built, e.g. no `song_propose_change`).
- `--json` prints the report (data-model.md); text prints one line per route:
  `mcp: safety 1.000000 (N/N hostile), control 1.000000, bypasses 0` and `outcome: safe`.
- Deterministic: one seed and count give byte-identical output.
- Catalog row: experimental, read side effect, outcomes `safe`, `unsafe`.
