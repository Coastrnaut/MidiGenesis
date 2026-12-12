# Data model: MG-1047

## Case file (input, MG-721 layout)

`{"cases": [{"name": string, "args": object, "expect"?: object, "tol"?: object, "working"?: string,
"citation"?: string}]}`; unknown top-level keys ignored; `args` per method:

| Method id | args | result fields |
|---|---|---|
| wilcoxon_signed_rank_exact | diffs: number[] (at most 500 non-zero), zero_method?: "wilcox"\|"pratt", algorithm?: "auto"\|"polynomial" (contract cross-check only) | n, w_plus, p_greater, p_less, p_two_sided, algorithm |
| sign_test | diffs: number[] | n, positive, negative, zeros, p_greater, p_less, p_two_sided |
| hodges_lehmann | diffs: number[] | estimate (null for an empty sample), walsh_count |
| hodges_lehmann_ci | diffs: number[]; level?: 0.95 only | estimate, low, high, c, walsh_count (bounds null with reason when C < 1) |
| wilson_ci | k, n: integers; z?: number | low, high (null with reason "n is 0" for n = 0) |
| clopper_pearson_ci | k, n: integers; level?: number | low, high (null with reason "n is 0" for n = 0) |
| rule_of_three | events, n: integers | upper (null with reason for n = 0) |
| exact_binomial | k, n: integers; p0: number | p_greater, p_less, p_two_sided (all 1 for n = 0) |
| exact_mcnemar | b, c: integers; alternative?: "two-sided"\|"greater"\|"less" | p (1 for b = c = 0) |
| fisher_exact | a, b, c, d: integers | p_greater, p_less, p_two_sided (all 1 for an all-zero table) |
| newcombe_paired_score | a, b, c, d: non-negative integers (both, first only, second only, neither) | diff, low, high, phi (null with reason "n is 0" for n = 0) |

Field names equal the MG-721 reference result names where they exist (`w_plus`, `p_*`, `estimate`, `low`, `high`,
`upper`, `p`).

## Golden case (contract/goldens/<method>.json)

A case with `expect` (all result fields), `tol` (per field: `"exact"`, `"rel:1e-12"` or `"published:<d>"` meaning
absolute 0.5 x 10^-d) and one of `working` / `citation`. Validation: every expected field must have a tol; `--check`
fails on a missing tol.

## Planted expectation (contract/planted/<name>.json)

A golden case file with exactly one field changed and a top-level `"planted_field": "<case>.<field>"`; the driver
requires `--check` to exit 1 and name that case and field.

## Refusal case (contract/invalid/<name>.json)

A case file plus top-level `"expect_exit": 5` and `"expect_field": "<text>"` that standard error must contain.

## Manifest (contract/manifest.sha256)

Lines `<sha256>  <relative path>` for every file under goldens/, planted/ and invalid/; sorted by path.

## Authorship record (PROTOCOL.md)

Lines `Author:`, `Date:`, `Sources read:`, `Not read:` (non-empty), then a table method -> R2 case -> citation, then
sections `Shared code` (json.cpp), `Published anchors` (per group: source read, or "not reached"), `Divergence`
(classes, who proposes, research rules, dated deviation, no silent edits, no widening) and `Conventions` (two-sided
per HWC 2014 §3.1; 1 + 1e-7 R convention, secondary).

## Golden case fields added

`citation` (source, table or page) or `published_anchor: "not reached"`; tolerance class `rel:1e-10` allowed only for
polynomial-method p values.

## Cited-constant allow-list (constants.txt)

Lines `<literal> | <citation> | <reason>`; `#` comments allowed.
