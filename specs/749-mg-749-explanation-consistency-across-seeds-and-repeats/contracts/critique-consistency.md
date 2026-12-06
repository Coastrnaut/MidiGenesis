# Contract: `studio critique consistency` (MG-749)

```
midigenesis_ws studio critique consistency --input <song.mgl> [--seeds 20261203,20261204,...] --json
```

Result (`mg.critique.consistency/1`), exit 0, outcome `measured`:

| field | meaning |
|-------|---------|
| seeds | compile seeds, given order (default 20261203..20261207) |
| threshold, precision | 0.15, 0.005 |
| metrics | the critic's default metrics |
| repeat_identity | {identical, first_difference} on the first seed's score |
| pairs | [{seed_a, seed_b, unchanged, flips, rate, per_metric}] for every seed pair |
| totals | {unchanged, flips, rate} over all pairs |
| mock | {label: mock, cost_usd: 0, seeds: [1..5], maps_differing} |
| note | flips are a property of the typicality design (song-median normalisation), not a defect |
| basis | `stability of located findings when their local facts do not change; not musical judgement` |

Errors (R6-061): `studio.usage.critique_consistency` 2 (positional words: the shared `studio.usage.params` 2; an input
of no studio format: the shared `studio.usage.input_format` 2); `studio.io.input` 3 (the MGL file cannot be read);
`studio.parse.mgl` 4; `studio.validation.mgl` 5. Read-only.
