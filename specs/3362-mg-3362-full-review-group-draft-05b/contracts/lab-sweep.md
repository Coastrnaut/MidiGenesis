# Contract: `studio lab sweep`

```
midigenesis studio lab sweep [--control complexity|energy] [--settings 5] [--seeds 8] [--presets techno,synthwave,jazz]
                             [--out FILE] [--json]
```

- Offline only. It writes nothing unless `--out` is given. `--out` names a new file: an existing one is refused with exit 2,
  `studio.usage.out` and its name, before any song is made, and stays as it is.
- Output (JSON): `{"schema":"mg.lab.sweep/1","design":{"settings","seeds","presets"},"target":"notes_per_bar",
  "controls":[{"id","verdict","named_presets","presets":[{"preset","verdict","cells","available_cells","median_rho"}],
  "cells":[{"preset","seed","available","failure","rho","notes_per_bar":[...],"loudness":[...]}],
  "moved":[{"field","preset","seed","settings"}]}],"not_swept":[{"id":"creativity","reason":"not swept: it acts as steps"}],
  "pass":bool,"text"}`. Numbers have up to 6 decimals. A rho, target or loudness that does not exist is null, never 0.
- Verdicts, the first that holds: `off_target`, `undetermined`, `inert`, `reversed`, `weak`, `responsive` (spec, session
  2026-12-25). The control takes the first in this order that any preset has; `named_presets` holds those presets.
- Exit codes: 0 when pass is true; 5 (`studio.validation.sweep`) when any control is not responsive, with the report; 2 (usage) with
  `studio.usage.control`, `studio.usage.settings` (3 to 21), `studio.usage.seeds` (1 to 100), `studio.usage.preset` (unknown or
  given twice) or `studio.usage.out`.
