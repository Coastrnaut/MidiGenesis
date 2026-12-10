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

## Not in the oracle (research second review S5)

Built from the product's public statistics header declarations (`include/midigenesis/analysis/experiment_stats.h`,
`include/midigenesis/analysis/paired_stats.h`, declarations only, as read for this table on 2026-12-09) and the MG-721
ids; one row per declared function (helpers grouped by name), covered by a named oracle method or not covered with a
reason. MG-1048 FR-009 and US3 #4 carry the same list.

| Header | Product function(s) | Oracle coverage |
|---|---|---|
| experiment_stats.h | wilcoxonSignedRank, signedRanks | covered: `wilcoxon_signed_rank_exact` |
| experiment_stats.h | signTest | covered: `sign_test` |
| experiment_stats.h | walshMedian | covered: `hodges_lehmann` (estimate) |
| experiment_stats.h | hodgesLehmann (percentile-bootstrap HL row) | not in the oracle: the bootstrap HL interval is not ported; only its estimate (`hodges_lehmann`) is covered; follow-up |
| experiment_stats.h | hodgesLehmannClustered | not in the oracle: cluster-bootstrap HL; follow-up |
| experiment_stats.h | hlExactInterval | not in the oracle: `hodges_lehmann_ci` is NOT its counterpart (normal-approximation C at level 0.95, HWC 2014 §3.2; the product function is the exact interval, default level 0.90); follow-up |
| experiment_stats.h | wilson, wilsonHalfwidth | `wilson` covered by `wilson_ci`; `wilsonHalfwidth` (planning formula) not in the oracle: sizing helper, no claim rests on it |
| experiment_stats.h | clopperPearson | covered: `clopper_pearson_ci` |
| experiment_stats.h | ruleOfThree | covered: `rule_of_three` |
| experiment_stats.h | binomialExact | covered: `exact_binomial` |
| experiment_stats.h | mcnemarExact | covered: `exact_mcnemar` |
| experiment_stats.h | fisherExact | covered: `fisher_exact` |
| experiment_stats.h | pairedRiskDifference | covered: `newcombe_paired_score` (Newcombe 1998 method 10) |
| experiment_stats.h | riskDifference | not in the oracle: unpaired Newcombe difference; follow-up |
| experiment_stats.h | mcnemarOddsRatio | not in the oracle: follow-up |
| experiment_stats.h | bcaCi | not in the oracle yet: `bca_ci` planned in MG-1048 (waits on MG-1042); not in the oracle until it lands |
| experiment_stats.h | bcaCi percentile fallback below 20 non-zero differences | not in the oracle yet: part of `bca_ci` in MG-1048 (FR-015, the fallback-band product finding) |
| experiment_stats.h | percentileBootstrapCi, clusterBootstrapCi, bootValues, bootIndexed, bootClusterIndexed, limits, quantile7 | not in the oracle yet: `percentile_bootstrap_ci`, `cluster_bootstrap_ci` planned in MG-1048 (waits on MG-1042); not in the oracle until it lands |
| experiment_stats.h | holm, bh, adjustFamilies | not in the oracle yet: `holm`, `bh_fdr` planned in MG-1048 (waits on MG-1042); not in the oracle until it lands; `adjustFamilies` (registry plumbing) stays out |
| experiment_stats.h | icc1 | not in the oracle yet: ICC(1) planned in MG-1048 (waits on MG-1042); not in the oracle until it lands |
| experiment_stats.h | permutationTest | not in the oracle: research ruling, Round 8 follow-up after MG-1048, oracle before first primary use |
| experiment_stats.h | tostPaired | not in the oracle: research ruling, follow-up, oracle before first primary use |
| experiment_stats.h | cohenKappa | not in the oracle: research ruling, follow-up, oracle before first primary use |
| experiment_stats.h | clusterMeanT, tSf | not in the oracle: research ruling, Round 8 follow-up after MG-1048, oracle now |
| experiment_stats.h | spearman, ranks, spearmanHalfwidth | not in the oracle: research ruling for `spearman`, follow-up, oracle now; helpers with it |
| experiment_stats.h | aucMannWhitney | not in the oracle: research ruling for `mann_whitney_auc`, follow-up, oracle now |
| experiment_stats.h | kendallTauB | not in the oracle: research ruling, no oracle |
| experiment_stats.h | rankBiserial | not in the oracle: effect-size row beside Wilcoxon; follow-up |
| experiment_stats.h | pearsonR, correlationRow, correlationMatrix, jacobiEigenvalues, averageLinkage, clustersAt, effectiveNumber, effectiveNumberCi, mtmm, knownGroups, cliffsDelta, songMeans | not in the oracle: metric-structure analyses (redundancy, MTMM, known groups), no primary claim; follow-up |
| experiment_stats.h | powerWilcoxon, powerSign, powerMcnemar, powerTost, powerBinomialLess, binomialMde, mde, wilcoxonCritical, nForPower, sizeEntry, freezeProblem, designEffect, effectiveN, newcombeHalfwidth, retrodesign | not in the oracle: sizing and power planning, no test result rests on them |
| experiment_stats.h | phi, phiInv, zOf, binomCdf, mean, median, finite, pySum, plainSum, pyRound6, equivalenceOutcome, effectRow | not in the oracle as separate methods: numeric and row helpers; the oracle has its own arithmetic |
| experiment_stats.h | PyRandom, RandomStream, drawIndices, drawClusterUnits, drawFlips, recordDraw, DrawRecordScope, PyInt | not in the oracle: random streams and CPython emulation; MG-1048 exact mode reads an index file instead |
| experiment_stats.h | validateMultiverse, specificationCurve, curveSvg, multiversePreregistered, analyseSpecificationRow, simCells, simReplication, runSimulation | not in the oracle: multiverse and coverage-simulation tooling |
| experiment_stats.h | registeredConstants, validatedMethods, methodBindings, referenceCall, checkReference, validatedMethodsDocument, normalizeEntryId, entryField, isPyNumber, pyNumber, pyRepr, pyFormatG, pyReprString, pyJsonDumps, pyFormatFixed, htmlEscape, pyStr, pyReprJson, sha256Text | not in the oracle: registry, formatting and I/O plumbing, not statistics |
| paired_stats.h | wilcoxonSignedRank (paired_stats) | covered: `wilcoxon_signed_rank_exact` |
| paired_stats.h | rankBiserial, bootstrapRankBiserial | not in the oracle: effect size and its percentile bootstrap; follow-up |
| paired_stats.h | holm (paired_stats) | not in the oracle yet: `holm` planned in MG-1048 (waits on MG-1042); not in the oracle until it lands |
| paired_stats.h | quantile7, mean, median (paired_stats) | not in the oracle as separate methods: helpers (quantile rule with MG-1048's bootstrap) |

## Shared code

`tests/oracles/metric_family/json.cpp` (the oracle family's own minimal JSON reader, MG-843) is shared oracle test
code, not product code. The target is created by `mg_add_oracle_target` with no product compile definitions, forced
includes or product include directories; the program reads only the files named on its command line.

## Published anchors

Per method group (paired, Hodges-Lehmann, proportions, Newcombe): not reached (S3 stays open: research supplies one
published value per group before the 400 USD study). No published table or worked example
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
- Hodges-Lehmann (`hodges_lehmann`, `hodges_lehmann_ci`) keeps zero differences: they are in the Walsh list and in n.

## Status

Second review by research (r8-oracle-protocol-review-2.md, at 90fe769c0): S2, S4, S6, S7, S8 accepted; S1 accepted for
Newcombe and the HL interval, its BCa part closed by the S5 rows above; S3 anchors open (research supplies them).
