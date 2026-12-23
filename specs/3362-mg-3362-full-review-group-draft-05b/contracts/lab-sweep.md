# Contract: `studio lab sweep`

```
midigenesis studio lab sweep [--control complexity|energy] [--settings 5] [--seeds 8] [--presets techno,synthwave,jazz]
                             [--out FILE] [--json]
```

- Offline only. It writes nothing unless `--out` is given.
- Output (JSON): `{"schema":"mg.lab.sweep/1","design":{...},"controls":[{"id","cells","defined_cells","median_rho",
  "verdict","moved":[...]}],"pass":bool}`. Keys are sorted, and numbers have 6 decimals.
- Exit codes: 0 when pass is true; 5 (validation) when any control is not responsive; 2 (usage) for an unknown control, a
  settings count below 3, or an unknown preset (`studio.usage.control`, `studio.usage.settings`, `studio.usage.preset`).
