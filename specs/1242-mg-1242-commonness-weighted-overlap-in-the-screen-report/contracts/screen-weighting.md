# Contract: commonness-weighted overlap (MG-1242)

Additive to `midigenesis.originality_screen/1`.

## Manifest
`midigenesis.screen_references/1` may carry `background: [{label, provenance, file}]` (0..64 entries; empty = none).
Unknown fields stay refused. Background files are read like sources (MGL realised with seed 1).
Errors: provenance -> `studio.validation.source` (exit 5); unreadable file -> `studio.io.reference` (exit 3);
unparsable -> `studio.parse.reference` (exit 4); more than 64 -> `studio.usage.references` (exit 2).

## Report
- `weighting.status`: `weighted` | `absent`.
- `weighting.rule`: "weight = 1 + ln((N + 1) / (df + 1)); weighted_overlap = sum of weights of shared n-grams / sum of
  weights of the reference line's n-grams".
- `weighting.reason` (absent only): "no background corpus declared".
- `matches[].weighted_overlap`: weighted only. Outcome, max_overlap, hit and order unchanged.
