# Data model: MG-714

## Declaration (`mg.multiverse.declaration/1`)
| Field | Type | Rule |
|---|---|---|
| schema | string | `mg.multiverse.declaration/1` |
| entry | string | entry id (E-NN or a planted name) |
| primary | string | primary id; names the output files |
| raw | string | raw table file name, relative to the results folder |
| raw_sha256 | string | sha256 of the raw file bytes; mismatch refused |
| dimensions | list | each `{name, options[], preregistered}`; names and options from the allowed vocabulary |
| failure_value | number, optional | value for technical failures and pessimistic unknowns (A2) |
| resamples | int, optional | bootstrap resamples per specification (default 1,999) |
| frozen_estimate | number, optional | only when the results folder has no result.json (A7) |

Allowed vocabulary: aggregation {seed_mean, seed_median}; zeros {drop, pratt}; exclusions {as_registered,
failures_as_failures}; unknown {exclude, pessimistic, incomparable}; test {wilcoxon, sign, permutation}; interval
{percentile, bca}; reference {any key present in the raw rows' `values`}. Undeclared dimensions take the first option
listed here (reference: the only key, else refused).

## Raw table (`mg.multiverse.raw/1`)
`rows`: list of `{unit, seed, status: ok|technical_failure, values: {reference: number|null}}`; a value is the signed
paired difference (treatment minus baseline); null means unknown.

## Specification curve (`mg.multiverse.curve/1`)
`entry, primary, frozen_estimate, frozen_source, declaration_sha256, raw_sha256, n_full, sampled (bool), seed,
specifications[] {id, options{dim: option}, preregistered, effect, estimate, interval[2], n_units, p_raw,
significant, agrees, reason?}, summary {n, same_sign_share, significant_share, median_effect, effect_range[2],
most_influential_dimension, label}, note` ("descriptive sensitivity analysis; no joint test; the frozen primary stays
the reported result"). No field named p for the multiverse as a whole.
