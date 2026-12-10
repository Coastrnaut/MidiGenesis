# Data model: MG-1048

## Adjustment case
args `{p: [..], alpha?}` -> expect `{adjusted_p: [.. input order], rejected: int}`.

## Bootstrap case
args `{units: [..]}` or `{clusters: [[..], ..]}`, `level`, and either `indices: <file in contract/indices>` (exact) or
`mc: {seed, stream, resamples}` -> expect `{lower, upper}` with tol class.

## Index matrix
MG-1042's export format (fixed when MG-1042 merges): resample count, row length, rows of 0-based indices.

## Parity row
`method | source | case | product | python | native | tol | verdict` (verdict `agree`, `disagree`, `python-not-run`).
