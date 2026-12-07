# Data model: `studio stats paired` (MG-899)

## Paired input (params, closed schema)

| field | type | default | rule |
|---|---|---|---|
| diffs | array of numbers | - | one of diffs or clusters is required; non-finite and non-numeric entries dropped |
| clusters | array of arrays of numbers | - | flattened in order for the tests; cluster bootstrap for HL |
| data | string (file path) | - | JSON object with the same fields; duplicates of inline params exit 2 |
| test | wilcoxon, sign, permutation | wilcoxon | |
| zero_method | wilcox, pratt (wilcoxon); drop, pratt (sign) | wilcox / drop | not allowed for permutation |
| alternative | two-sided, greater, less | two-sided | permutation: two-sided only |
| hl | boolean | false | Hodges-Lehmann row |
| resamples | integer >= 1 | 10000 (registered) | override listed |
| seed | integer >= 0 | 20261203 (registered) | bootstrap seed; permutation uses MULTIVERSE_SEED 20261203 unless given |
| level | number in (0, 1) | 0.95 | |
| mde_power | number in (0, 1) | - | MDE requested |
| alpha | number in (0, 1) | 0.05 | MDE power alpha |
| reps | integer >= 1 | 10000 (registered) | override listed |
| tost_margin | number > 0 | - | TOST requested |

## Paired result (mg.stats.paired/1)

| field | type | source |
|---|---|---|
| schema | "mg.stats.paired/1" | |
| test, method | string | test name, validated method id |
| n, pairs, zeros | int | test output (pairs: finite differences) |
| p_two_sided, p_greater, p_less, p | number or null | test output; null where the test has no such p |
| alternative | string | |
| test_result | object | full stats.py output of the test |
| estimable | bool; reason string when false | |
| hl | object or absent | `hodges_lehmann` row |
| mde | object or absent | {value, reached, note, n, target, alpha, reps, seed, bound, tol} |
| tost | object or absent | `tost_paired` row |
| overrides | object or absent | {name: {registered, given}} |
