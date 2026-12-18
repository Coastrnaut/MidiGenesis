# Data model: MG-3650

## Run receipt (`mg.run.receipt/1`)

| Field | Meaning |
|-------|---------|
| schema, kind | `mg.run.receipt/1`; `experiment` or `morph` |
| number | the NNNN in its file name |
| started_utc, started_ns | when the run began |
| stop | the run's stop or completion reason |
| wall_seconds | elapsed wall time |
| cpu_seconds, cpu_scope, cpu_scope_own | own-scope CPU, or null with the scope named |
| workers | the worker count |
| cache | `{state: cold, warm or mixed, reused, computed}` |
| hashes | `{binaries: {name: sha256}, scripts: {name: sha256}}` |
| inputs | experiment: plan fingerprint, run id, source sha256; Morph: source sha256, lane, section, lead |
| report | `{file, sha256}` of the numbered report copy (experiment), or null |
| sha256 | the mg_evidence fingerprint of everything above |

## Speed comparison output

`{arms: [A, B], pairs: [{a, b, wall_a, wall_b, cpu_a, cpu_b}], wall_ratio_median, cpu_ratio_median, summary}`, or
`{error: "<code>: <detail>"}` with exit 2.
