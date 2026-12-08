# Contract: `mg_evidence reproduce` (MG-954)

```text
mg_evidence reproduce --build-dir DIR [--root DIR] [--out DIR] [--track A|B|C [--causes FILE]] [--json]
```

| case | stdout | exit |
|---|---|---|
| reproduced (no `--track`) | the report, evidence.py's bytes | 0 |
| differs or wrong_build (no `--track`) | the report | 5 |
| `--track`: every entry reproduced or reproduced within tolerance | the report (track document in reproduce-track.json) | 0 |
| `--track`: any entry failed or not reproduced | the report | 5 |
| no `--build-dir`; `--track` not A/B/C; `--causes` without `--track`; `--out` inside the results of record, the evidence release or a run folder | `error: ...` | 2 |
| record missing or without source_commit; build folder missing; output folder not empty; run-all failed; a shadow render error; the report cannot be written | `error: <evidence.py text or declared text>` | 3 |
| malformed cause file; a missing required key; a refused path; a secret-like argument | `error: ...` naming the entry, key or code | 5 |

- Re-run: `mg_evidence run-all --rerun-all --bin-root DIR --out <out>/pipeline --root ROOT` (MG-950), no timeout of
  its own beyond run-all's per-entry 7200 s.
- With `--json`: the envelope (docs/cli/schema/evidence-reproduce.schema.json) holds `report` and, with `--track`,
  `track` (docs/cli/schema/evidence-reproduce-track.schema.json).
- Cause file: MG-907's mg.evidence.equiv.causes/1.
- Keys read from other programs (condition 10) and raises to records (condition 5): plan.md.
- `evidence.r7_reproduce` and `evidence.r7_reproduce_tracks` print their OK line only on a full pass, with FAIL lines
  matched by FAIL_REGULAR_EXPRESSION `FAIL `, and each holds one planted failing verdict.
