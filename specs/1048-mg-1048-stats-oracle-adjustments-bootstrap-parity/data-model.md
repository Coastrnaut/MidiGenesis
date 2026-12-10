# Data model: MG-1048

## Adjustment case
args `{p: [..], alpha?}` -> expect `{adjusted_p: [.. input order], rejected: int}`.

## Bootstrap case
args `{units: [..]}` or `{clusters: [[..], ..]}`, `level`, and either `indices: <file in contract/indices>` (exact) or
`mc: {seed, stream, resamples}` -> expect `{estimate, low, high, resamples}` (cluster also `clusters`) with tol
class (field names as FR-015; wording aligned at converge T019).

## Index matrix
MG-1042's export format (fixed when MG-1042 merges): resample count, row length, rows of 0-based indices.

## Parity row
`method | source | case | product | python | native | tol | verdict` (verdict `agree`, `disagree`, `python-not-run`).

## BCa case (FR-015)
args `{diffs: [..], level?}` plus `indices` (exact) or `mc` -> expect `{estimate, low, high, z0, acceleration, nonzero,
method}`; `method` is `bca` or `percentile_fallback` (with `reason`); tol rel:1e-12 (exact mode).

## ICC case (FR-016)
args `{groups: [[..], ..]}` -> expect `{icc}` (null with reason when the denominator is 0); refusals: fewer than 2
groups, an empty group, N = k.

## Coverage row (parity report, FR-009)
`source (MG-721 id | product function) | covered_by (oracle method | none) | reason`.
