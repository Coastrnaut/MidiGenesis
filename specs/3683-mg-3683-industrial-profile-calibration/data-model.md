# Data model: MG-3683

## WeightProfile (core, extended)

| field | v1 profiles | v2 |
|---|---|---|
| name | unchanged | `industrial-v2` |
| weights, targets, basis | unchanged | equal weights (normalised), median targets |
| tolerances | empty | IQR/2 per term |
| scales | empty | max(IQR, 0.01) per term |
| version | empty (reported as `<name>-v1`) | `industrial-v2` |
| sha256 | empty | the resource file's sha256 (LF form) |

## Profile document `mg.weight_profile/1`

`schema`, `version`, `base` (`industrial`), `dialect`, `basis`, `seed`, `terms` (object: id -> {weight, target,
tolerance, scale, iqr, origin}), `excluded_terms` (id -> {unknown, known}), `split` ({calibrate: [titles],
check: [titles], excluded: [titles]}), `inputs` ({list_sha256, charts: [{title, sha256}], lead_map_sha256,
format_sha256 or null, keymap}), `rule` (the band formula in words), `note`.

## Split file (TSV)

`title<TAB>half` with half `calibrate`, `check` or `excluded`, sorted by title.

## Calibration report `mg.profile_calibration/1`

`profile_version`, `profile_sha256`, `seed`, `counts`, `terms` (id -> {known, unknown, q1, median, q3, iqr, kept}),
`check` ({v1: dist, v2: dist}) with dist = {n, min, q1, median, q3, max}, `convention` text.
