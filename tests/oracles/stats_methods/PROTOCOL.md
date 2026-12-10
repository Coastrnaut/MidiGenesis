# Protocol: independent statistics oracle `mg_oracle_stats_methods` (MG-1047, MG-1048)

Author: G12 agent session (Round 8 group G11, independent oracles); did not write the Round 7 product port (MG-898..905) or `stats.py`
Date: 2026-12-09
Sources read: repository files only (listed at the end of this line); no paper or book was opened in this session, the methods are written from the author's knowledge of the cited literature, which research may check: Wilcoxon 1945; Pratt 1959 (zero rule); Hollander, Wolfe and Chicken 2014, Nonparametric Statistical Methods, 3rd ed., §3.1 (signed-rank test, two-sided convention), §3.2 (Hodges-Lehmann estimate and large-sample interval), §3.4 (sign test); Hodges and Lehmann 1963; Wilson 1927; Clopper and Pearson 1934; Hanley and Lippman-Hand 1983 (rule of three); McNemar 1947; Agresti 2013 §3.5 and §11.1; Fisher 1935; Newcombe 1998 (Statistics in Medicine 17:2635-2650, method 10); R `binom.test` and `fisher.test` documentation (method of small p-values). Repository files read: the MG-721 reference case files' argument names (`tests/r6/stats/reference/*.json`); product header declarations only (`include/midigenesis/analysis/experiment_stats.h`, `include/midigenesis/analysis/paired_stats.h`, the argument mapping of `referenceCall`); a literal-only grep (`grep -o` of 8+ digit decimals) of the product headers named in the guard rule, used to pick the planted constant
Not read: the bodies of `src/analysis/experiment_stats_*.cpp`, `src/analysis/paired_stats.cpp`, `src/core/portable_math.cpp`, `scripts/experiments/stats.py`, `tests/r6/stats/stats_reference.py`, MG-863's `tests/oracles/stats/stats.cpp`, and the product lines research named for the paired Newcombe interval and the Hodges-Lehmann interval

## Methods (rule R2 case per method)

| Method id | Oracle algorithm | Citation in the source | R2 case |
|---|---|---|---|
| wilcoxon_signed_rank_exact | doubled mid-ranks; m <= 25 non-zero: full enumeration of all 2^m sign vectors (Gray code); 26..500: generating-function product of (1 + x^(2r)) / 2 over doubled ranks in double; above 500 refused | Wilcoxon 1945; Pratt 1959; HWC 2014 §3.1 | separate method (product: recursion over rank sums per its header comment); the two oracle methods cross-check each other for m <= 25 |
| sign_test | zeros dropped; binomial(n, 1/2) tails by integer binomial coefficients | HWC 2014 §3.4 | one practical method, written from the source |
| hodges_lehmann | median of the sorted list of all n(n+1)/2 Walsh averages | Hodges and Lehmann 1963; HWC 2014 §3.2 | separate method (sorted list) |
| hodges_lehmann_ci | sorted Walsh list; C = floor(n(n+1)/4 - z sqrt(n(n+1)(2n+1)/24) + 0.5); bounds W_(C), W_(M+1-C); level 0.95 only | HWC 2014 §3.2 | separate method, written from the book |
| wilson_ci | closed form, z = 1.959963984540054; boundary bounds 0 and 1 set exactly | Wilson 1927 | one method, from the source |
| clopper_pearson_ci | bisection on exact binomial tails; closed forms at k = 0 and k = n | Clopper and Pearson 1934 | separate method (no beta quantile) |
| rule_of_three | 3 / n for zero events | Hanley and Lippman-Hand 1983 | one method |
| exact_binomial | pmf by recurrence (integer counts / 2^n at p0 = 1/2); two-sided by small p-values | R `binom.test` documentation | one method |
| exact_mcnemar | exact binomial on b of b + c at 1/2 | McNemar 1947; Agresti 2013 §11.1 | one method |
| fisher_exact | hypergeometric support enumerated with integer counts; two-sided by small p-values | Fisher 1935; Agresti 2013 §3.5; R `fisher.test` documentation | one method |
| newcombe_paired_score | Wilson limits of both marginals, phi, delta and epsilon | Newcombe 1998 method 10 | one method, from the paper |

## Shared code

`tests/oracles/metric_family/json.cpp` (the oracle family's own minimal JSON reader, MG-843) is shared oracle test
code, not product code. The target is created by `mg_add_oracle_target` with no product compile definitions, forced
includes or product include directories; the program reads only the files named on its command line.

## Published anchors

Per method group (paired, Hodges-Lehmann, proportions, Newcombe): not reached. No published table or worked example
was read in this session, so every golden is hand-worked (exact rational counting or written closed forms) and no
golden carries a `citation` to a table. Open item for research: one cited value per group.

## Divergence

A difference between this oracle and the product, the MG-721 reference or a golden is classified as one of: product
defect, oracle defect, spec ambiguity. Engineering proposes the class with the written definition and the evidence;
research rules. An oracle defect is fixed only under a dated deviation entry, and every leg (goldens, planted rows,
parity) is rerun. No silent golden or oracle edit; no tolerance widening after a failure.

## Conventions

- Two-sided p for Wilcoxon, sign test and McNemar at 1/2: twice the smaller one-sided tail, capped at 1 (HWC 2014 §3.1).
- Two-sided p for the exact binomial and Fisher tests: sum of the probabilities no larger than the observed one times
  1 + 1e-7 (method of small p-values; the factor is the convention of R, secondary).
- Result field `n` of Wilcoxon and the sign test is the number of non-zero differences.

## Status

Ready for research's R7 review (second PROTOCOL review requested in the protocol review of 2026-12-09 is pending).
