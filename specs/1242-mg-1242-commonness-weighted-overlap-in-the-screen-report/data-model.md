# Data Model: commonness-weighted overlap

## Background corpus (ScreenOptions.background)
List of ScreenSource: label (1..128 bytes, unique within the background), provenance (`original` | `approved:<note>`),
identity ({file, sha256} when read from a file), lines. At most 64 pieces. Errors: `screen.background` (more than 64),
`screen.label`, `screen.provenance`.

## Weight
`w(g) = 1 + ln((N + 1) / (df(g) + 1))`, N = pieces, df(g) = pieces whose n-gram union contains g.

## Report additions
- `weighting` (always): `{status: "weighted", rule, pieces, background: [{label, provenance, file?, sha256?}]}` or
  `{status: "absent", reason: "no background corpus declared"}`.
- per match, with a corpus only: `weighted_overlap` (6 decimals).
