# Protocol: independent statistics oracle `mg_oracle_stats_methods` (MG-1047, MG-1048, MG-1083j, MG-1083k)

Author: G12 agent session (Round 8 group G11, independent oracles); did not write the Round 7 product port (MG-898..905) or `stats.py`
Date: 2026-12-09 (MG-1047); 2026-12-10 (MG-1048 additions); 2026-12-10 (MG-1083j additions, Round 8 slot agent; did not write the product port or stats.py); 2026-12-10 (MG-1083k additions, Round 8 slot agent; did not write the product port or stats.py)
Sources read: repository files only (listed at the end of this line); no paper or book was opened in this session, the methods are written from the author's knowledge of the cited literature, which research may check: Wilcoxon 1945; Pratt 1959 (zero rule); Hollander, Wolfe and Chicken 2014, Nonparametric Statistical Methods, 3rd ed., §3.1 (signed-rank test, two-sided convention), §3.2 (Hodges-Lehmann estimate and large-sample interval), §3.4 (sign test); Hodges and Lehmann 1963; Wilson 1927; Clopper and Pearson 1934; Hanley and Lippman-Hand 1983 (rule of three); McNemar 1947; Agresti 2013 §3.5 and §11.1; Fisher 1935; Newcombe 1998 (Statistics in Medicine 17:2635-2650, methods 8 and 10; MG-1129: the p. 2639 definitions and the Table III values as quoted in research's check note docs/lab/research-review-audit/agents-1210b/b11-newcombe-method10-check.md and rulings 36 on research/paper, not the product's code); R `binom.test` and `fisher.test` documentation (method of small p-values). MG-1048 (same rule, no paper opened): Holm 1979 (Scand J Statist 6:65-70, step-down); Benjamini and Hochberg 1995 (J R Stat Soc B 57:289-300, step-up); Efron and Tibshirani 1993, An Introduction to the Bootstrap, ch. 13 (percentile interval) and §14.3 (BCa); Efron 1987 (JASA 82:171-185); Abramowitz and Stegun 1964, 26.2.2 and 7.1.2 (Phi through erfc); Hyndman and Fan 1996 (Am Stat 50:361-365, quantile type 7); O'Neill 2014 (PCG, HMC-CS-2014-0905, PCG32 XSH RR 64/32 and its demo output); Shrout and Fleiss 1979 (Psychol Bull 86:420-428, ICC(1)); McGraw and Wong 1996 (Psychol Methods 1:30-46, n0 with unequal groups). Repository files read: the MG-721 reference case files' argument names (`tests/r6/stats/reference/*.json`); product header declarations only (`include/midigenesis/analysis/experiment_stats.h`, `include/midigenesis/analysis/paired_stats.h`, the argument mapping of `referenceCall`); a literal-only grep (`grep -o` of 8+ digit decimals) of the product headers named in the guard rule, used to pick the planted constant; MG-1048: the MG-721 contract text naming the bootstrap quantile rule (`docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md` line 29, `bootstrap` row, `quantile: "type7"`) and the MG-721 spec/plan wording of the two-stage cluster bootstrap (`specs/721-mg-721-statistics-library-validation/plan.md` D2); the MG-721 reference files in full for `holm`, `bh_fdr`, `icc_oneway`, `percentile_bootstrap_ci` and `cluster_bootstrap_ci` (their expected values and exact distributions, which the parity and Monte Carlo tests use; the BH 1995 and Shrout-Fleiss anchors are taken from their citations there); `tests/r6/runner/test_stats_parity.py` for its call surface (the `studio stats` command lines, `clean`, the `*_cases` and `*_expected` builders; FR-012 allows it); the MG-899..902 command contracts and data models (`specs/899..902/contracts`, `data-model.md`); the product's command outputs, observed by running `midigenesis_studio_core studio stats ...` on sample params
Not read: the bodies of `src/analysis/stats/experiment_stats_*.cpp`, `src/analysis/stats/paired_stats.cpp`, `src/core/portable_math.cpp`, `scripts/experiments/stats.py`, `tests/r6/stats/stats_reference.py`, MG-863's `tests/oracles/stats/stats.cpp`, and the product lines research named for the paired Newcombe interval and the Hodges-Lehmann interval; MG-1048: the bodies of the product's `holm`, `bh`, `percentileBootstrapCi`, `clusterBootstrapCi`, `bcaCi`, `icc1`, `quantile7`, `RandomStream` and `PyRandom`, and the stats.py functions they port
MG-1083j sources (same rule: no paper opened, written from the author's knowledge, research may check): Spearman 1904 (Am J Psychol 15:72-101); Kendall and Gibbons 1990 ch. 3 (mid-ranks); Mann and Whitney 1947 (Ann Math Statist 18:50-60); Bamber 1975 (J Math Psychol 12:387-415, AUC with ties one half); Cliff 1993 (Psychol Bull 114:494-509); Student 1908 (Biometrika 6:1-25); Abramowitz and Stegun 1964, 26.5.8, 26.7.1, 26.7.3, 26.7.4 (t tails, incomplete beta continued fraction); Cohen 1960 (Educ Psychol Meas 20:37-46); Breslow and Day 1980 §5.2 and Agresti 2013 §11.1 (conditional odds ratio of matched pairs); Newcombe 1998 (Stat Med 17:873-890, method 10, unpaired difference); Kish 1965 §8.2 (design effect). MG-1083j repository files read: the MG-721 reference files of spearman, mann_whitney_auc, cluster_mean_t, cohen_kappa (arguments and values); the `studio stats` contracts of specs/900, 901, 903 and 705 (signatures); the product's result JSON seen by running `studio stats`; `tests/r6/runner/test_stats_parity.py` (which stats.py function backs each result block). Not read: the bodies of stats.py and of src/analysis.
MG-1083k sources (same rule: no paper opened, written from the author's knowledge, research may check): Fisher 1935, The Design of Experiments §21 (sign-flip randomization test of paired differences); Good 2005, Permutation, Parametric and Bootstrap Tests of Hypotheses, ch. 3; Miettinen 1968 (Biometrics 24:339-352, power of the matched-pairs test) and Agresti 2013 §11.1 (exact McNemar); Bamber 1975 and Cliff 1993 (pooled known-groups AUC and delta, as MG-1083j); Wilson 1927 (score interval width); Newcombe 1998 (Stat Med 17:873-890, method 10 at planned proportions); Fisher 1921 (z transform) and Bonett and Wright 2000 (Psychometrika 65:23-28, Spearman standard error). MG-1083k repository files read: the MG-721 reference file `permutation_test.json` and the MG-903 `tests/r6/stats/power_reference.json` (arguments, used as parity inputs; values not used for goldens); the `studio stats` contracts of specs/899, 901 and 903 (text); the product's result JSON seen by running `studio stats paired`, `power` and `association` on sample params; `tests/r6/runner/test_stats_parity.py` (case lists and which stats.py function backs each block). Not read: the bodies of stats.py and of src/analysis.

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
| exact_binomial | pmf by recurrence (integer counts / 2^n at p0 = 1/2); two-sided by small p-values; null with reason `no trials` at n = 0 | R `binom.test` documentation | one method |
| exact_mcnemar | exact binomial on b of b + c at 1/2 | McNemar 1947; Agresti 2013 §11.1 | one method |
| fisher_exact | hypergeometric support enumerated with integer counts; two-sided by small p-values | Fisher 1935; Agresti 2013 §3.5; R `fisher.test` documentation | one method |
| newcombe_paired_score | Wilson limits of both marginals, phi, delta and epsilon; method 10 (MG-1129): phi numerator max(eh - fg - n/2, 0) when eh > fg, eh - fg otherwise, phi 0 when the margin product is 0 | Newcombe 1998 (paired, Stat Med 17:2635-2650) p. 2639, method 10; goldens are the rulings-36 Table III rows | one method, from the paper |
| newcombe_paired_score_m8 (MG-1129) | as above with the plain phi (eh - fg) / sqrt(margin product): method 8, which the product's default paired interval computes | Newcombe 1998 (paired) p. 2639, method 8 | one method, from the paper (same oracle helper, flag off) |
| holm (MG-1048) | stable sort by (p, index); running max of min(1, (m - j + 1) p_(j)); input order out; rejected = #{adjusted <= alpha} | Holm 1979 | one practical method; independence by authorship and goldens |
| bh_fdr (MG-1048) | stable sort by (p, index); running min from the top of min(1, m p_(j) / j); rejected = #{adjusted <= q} | Benjamini and Hochberg 1995 | one practical method; independence by authorship and goldens |
| percentile_bootstrap_ci (MG-1048) | resample means on an index matrix (exact mode) or on PCG32 draws (Monte Carlo); type 7 quantiles at alpha/2, 1 - alpha/2 | Efron and Tibshirani 1993 ch. 13; Hyndman and Fan 1996 type 7 (MG-721 rule) | separate check: exact mode checks the quantile arithmetic on given draws; Monte Carlo uses a different generator family (PCG32) and is compared with the MG-721 exact distribution |
| cluster_bootstrap_ci (MG-1048) | two-stage: k clusters with replacement, then each chosen cluster's units with replacement; mean of all resampled units | MG-721 plan D2 (two-stage); Efron and Tibshirani 1993 | as above |
| bca_ci (MG-1048) | z0 = Phi^-1(#{theta* < theta_hat} / B); jackknife acceleration; alpha_k = Phi(z0 + (z0 + z_k) / (1 - a (z0 + z_k))); type 7 at alpha_k; percentile fallback below 20 non-zero differences or with z0 undefined | Efron 1987; Efron and Tibshirani 1993 §14.3; A and S 26.2.2 | one method from the sources; Phi^-1 by bisection on erfc, no rational approximation |
| icc_oneway (MG-1048) | one-way ANOVA MSB, MSW; n0 = (N - sum n_i^2 / N) / (k - 1); (MSB - MSW) / (MSB + (n0 - 1) MSW); null with a reason at a zero denominator | Shrout and Fleiss 1979 case 1; McGraw and Wong 1996 | one method, from the sources |
| spearman (MG-1083j) | Pearson correlation of mid-ranks (stable sort, ties share the average rank); null when a side is constant; unequal lengths and fewer than 2 pairs refused | Spearman 1904; Kendall and Gibbons 1990 | one method, from the sources |
| mann_whitney_auc (MG-1083j) | count of (high, low) pairs: (#greater + #ties / 2) / (n_h n_l); null with an empty group | Mann and Whitney 1947; Bamber 1975 | one method (pair count; the product's rank form is a different route) |
| cliffs_delta (MG-1083j) | (#greater - #less) / (n_h n_l) over the same pair count; null with an empty group | Cliff 1993 | one method |
| cluster_mean_t (MG-1083j) | one-sample t on the cluster means against mu, df k - 1; P(T > t) = I_{df/(df+t^2)}(df/2, 1/2) / 2 by the Lentz continued fraction (symmetry switch above (a+1)/(a+b+2)); null below 2 clusters or with no spread | Student 1908; A and S 26.7.1, 26.5.8 | separate check: goldens worked by the finite closed forms 26.7.3 (odd df) and 26.7.4 (even df) at 60 digits |
| cohen_kappa (MG-1083j) | (po - pe) / (1 - pe) over the joint category set; null when pe = 1 | Cohen 1960 | one method |
| mcnemar_odds_ratio (MG-1083j) | b / c; limits p / (1 - p) of the oracle's Clopper-Pearson limits of b of b + c; infinite values (c = 0) and b = c = 0 null | Breslow and Day 1980; Agresti 2013 §11.1 | one method, reusing the oracle's own Clopper-Pearson |
| newcombe_unpaired_score (MG-1083j) | Wilson limits per arm; d -/+ sqrt of the squared distances to the limits (method 10); null with an empty arm | Newcombe 1998 (unpaired, Stat Med 17:873-890) | one method, from the paper |
| design_effect (MG-1083j) | 1 + (m - 1) icc (icc default 0.3) | Kish 1965 | one closed form |
| effective_n (MG-1083j) | units / (1 + (m - 1) icc) (m default 1, icc default 0.3) | Kish 1965 | one closed form |
| rank_biserial (MG-1919) | doubled mid-ranks of abs(d) over the non-zero differences (Pratt: zeros ranked, then dropped); (W+ - W-) / (W+ + W-); null with a reason when W+ + W- = 0 | Kerby 2014; Pratt 1959 | separate method (own sums over the doubled ranks; goldens worked by hand) |
| permutation_test_exact (MG-1083k) | all 2^m sign vectors of the m non-zero differences; two-sided p = #{abs(S*) >= abs(S_obs) - 1e-9 sum abs(d)} / 2^m (floating ties count); n and mean over all differences; above 20 non-zero refused | Fisher 1935 §21; Good 2005 ch. 3 | separate method (mask enumeration; goldens counted on integer-scaled inputs); the product's sampled branch (above 16) is not covered |
| power_mcnemar (MG-1083k) | sum of trinomial cells C(n,B) C(n-B,C) p_b^B p_c^C (1-p_b-p_c)^(n-B-C) whose exact McNemar p (the oracle's `exact_mcnemar`) is <= alpha; alternative default greater, alpha 0.05; n 1..200 | Miettinen 1968; Agresti 2013 §11.1 | separate check: goldens are rational sums worked by hand |
| known_groups_estimate (MG-1083k) | high and low values pooled over all songs; AUC and Cliff's delta by the MG-1083j pair count; null with an empty pooled group | Bamber 1975; Cliff 1993 | one method (reuses the oracle's own pair count) |
| wilson_halfwidth (MG-1083k) | z sqrt(p (1 - p) n + z^2 / 4) / (n + z^2) at the planned p | Wilson 1927 | one closed form |
| newcombe_halfwidth (MG-1083k) | (U - L) / 2 of method 10 with the Wilson limits at the planned p1, p2 (exact 0 and 1 at the boundaries) | Newcombe 1998 (unpaired) | one closed form |
| spearman_halfwidth (MG-1083k) | (tanh(atanh rho + z se) - tanh(atanh rho - z se)) / 2, se = sqrt((1 + rho^2 / 2) / (n - 3)); null at n <= 3 or abs(rho) = 1 | Fisher 1921; Bonett and Wright 2000 | one closed form |

### MG-1048 rules

- Quantile rule (FR-014): the MG-721 contract text names it in `docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md`
  line 29, `bootstrap` row: `{seed: 20261203, resamples: 10000, level: 0.95, quantile: "type7", statistic: "mean"}`.
  Type 7 (Hyndman and Fan 1996): for ascending x_0..x_{B-1}, h = (B - 1) q, value x_floor(h) + (h - floor(h))
  (x_floor(h)+1 - x_floor(h)).
- Index matrix (exact mode): `mg.stats.indices/1` (specs/1048-.../research.md R10; MG-1042 fixed no product export, lead
  decision, reversible): header `mg.stats.indices/1 resamples=<B> units=<n>` or `... clusters=<k>`, then B rows of
  0-based indices; malformed headers, wrong row counts or lengths and out-of-range indices are refused (exit 5).
  Accepted as the oracle's input format by dated amendment (2026-12-10, research rulings section 21; MG-1048 FR-021):
  cluster indices refer to the non-empty clusters in input order (an input with empty clusters is mapped by dropping
  them first, as the product does) and unit indices to that cluster's own unit list; the file carries draws, not
  statistics, so the consumer applies the method's own undefined-resample rule; lines are canonical (single spaces, no
  tab, no leading or trailing blank; the manifest hashes LF-normalised text) and a non-canonical line is refused
  (exit 5); a `data_sha256` header key is deferred to `/2`. Product percentile, cluster and BCa bounds are not
  "oracle-checked" until the product exports its own draws in this format.
- Monte Carlo generator: PCG32 XSH RR 64/32 (O'Neill 2014), multiplier on constants.txt, checked against the demo
  vector (`contract/pcg32_vector.txt`); seed 20261209, stream 54, 200,000 resamples (FR-004).
- Monte Carlo tolerance, frozen before any run (research R3, S9): per bound |mc - exact| <= max(0.02 x exact interval
  width, 3 x SE), SE = sqrt(q (1 - q) / B) / f(x_q), f = the exact probability of the value at x_q divided by its gap to
  the neighbouring values. The SE formula is frozen; the 0.02 x width floor is the binding term (it was the larger term
  on every bound of the first run).
- Ties (Holm, BH): stable by original index; adjusted values reported in input order.
- Test-only plants: `holm-step` (multiplier m - i for the 1-based rank i), `index-off-by-one` (each unit index v read as
  v - 1, cyclic); each breaks at least one golden (contract mutation rows).
- Three-way parity (`governance.r6_stats_parity_native`, `parity/ThreeWayParity.cmake`): product command results,
  stats.py through `test_stats_parity.py`'s builders (pinned CPython only, else Not Run) and this oracle on the cases of
  `parity/cases.json`; tolerance exact for counts and decisions, rel:1e-12 for continuous values (it dominates 4 ULP);
  bootstrap rows compare the estimate only (no product index export); MG-1083j: `rel:1e-10` for Student t p values
  (continued fraction), `published:4` and `published:6` for the Student 1908 values; classified differences awaiting research's
  ruling are listed in `parity/divergences.json` (reported KNOWN, never a tolerance change).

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
| experiment_stats.h | wilson, wilsonHalfwidth | `wilson` covered by `wilson_ci`; `wilsonHalfwidth` covered by `wilson_halfwidth` (MG-1083k) |
| experiment_stats.h | clopperPearson | covered: `clopper_pearson_ci` |
| experiment_stats.h | ruleOfThree | covered: `rule_of_three` |
| experiment_stats.h | binomialExact | covered: `exact_binomial` |
| experiment_stats.h | mcnemarExact | covered: `exact_mcnemar` |
| experiment_stats.h | fisherExact | covered: `fisher_exact` |
| experiment_stats.h | pairedRiskDifference | covered: `newcombe_paired_score_m8` (Newcombe 1998 method 8, plain phi; MG-1129 corrected the earlier method-10 label) |
| experiment_stats.h | pairedRiskDifferenceM10 | covered: `newcombe_paired_score` (Newcombe 1998 method 10; MG-1129, parity entries with `newcombe_method` 10) |
| experiment_stats.h | riskDifference | covered: `newcombe_unpaired_score` (MG-1083j; estimate and both limits) |
| experiment_stats.h | mcnemarOddsRatio | covered: `mcnemar_odds_ratio` (MG-1083j; estimate and both limits) |
| experiment_stats.h | bcaCi | covered by `bca_ci` (MG-1048) on given draws; not compared with the product: the product exports no resample indices (research R10) |
| experiment_stats.h | bcaCi percentile fallback below 20 non-zero differences | `bca_ci` falls back below 20 non-zero differences or with z0 undefined (FR-015); product finding: the product falls back only below 2 units (fallback band, reported by the parity driver) |
| experiment_stats.h | percentileBootstrapCi, clusterBootstrapCi, bootValues, bootIndexed, bootClusterIndexed, limits, quantile7 | covered by `percentile_bootstrap_ci`, `cluster_bootstrap_ci` (MG-1048): estimate compared three-way; bounds checked on given draws and by Monte Carlo against the MG-721 exact distributions (no product index export) |
| experiment_stats.h | holm, bh, adjustFamilies | `holm`, `bh` covered by `holm`, `bh_fdr` (MG-1048); `adjustFamilies` (registry plumbing) not in the oracle |
| experiment_stats.h | icc1 | covered by `icc_oneway` (MG-1048), the estimate; its cluster-bootstrap interval is not compared |
| experiment_stats.h | permutationTest | exact branch (at most 16 non-zero differences) covered by `permutation_test_exact` (MG-1083k); the sampled branch above 16 is not in the oracle (seeded draws, no export, research R10) |
| experiment_stats.h | tostPaired | not in the oracle: research ruling, follow-up, oracle before first primary use (MG-1083j remaining list) |
| experiment_stats.h | cohenKappa | covered: `cohen_kappa` (MG-1083j; kappa, po, pe) |
| experiment_stats.h | clusterMeanT, tSf | covered: `cluster_mean_t` (MG-1083j; t, df, mean, sd and the three p values; `tSf` through them) |
| experiment_stats.h | spearman, ranks, spearmanHalfwidth | `spearman` and `ranks` covered by `spearman` (MG-1083j; the bootstrap row compares the estimate only, research R10); `spearmanHalfwidth` covered by `spearman_halfwidth` (MG-1083k) |
| experiment_stats.h | aucMannWhitney | covered: `mann_whitney_auc` (MG-1083j) |
| experiment_stats.h | kendallTauB | not in the oracle: research ruling, no oracle |
| experiment_stats.h | rankBiserial | covered: `rank_biserial` (MG-1919), compared three-way through `studio stats paired` (wilcox and Pratt keys) |
| experiment_stats.h | pearsonR, correlationRow, correlationMatrix, jacobiEigenvalues, averageLinkage, clustersAt, effectiveNumber, effectiveNumberCi, mtmm, knownGroups, cliffsDelta, songMeans | `cliffsDelta` covered by `cliffs_delta` (MG-1083j); `knownGroups` estimate covered by `known_groups_estimate` (MG-1083k; its cluster-bootstrap interval is not compared, research R10); the rest not in the oracle: metric-structure analyses (redundancy, MTMM), no primary claim; follow-up |
| experiment_stats.h | powerWilcoxon, powerSign, powerMcnemar, powerTost, powerBinomialLess, binomialMde, mde, wilcoxonCritical, nForPower, sizeEntry, freezeProblem, designEffect, effectiveN, newcombeHalfwidth, retrodesign | `designEffect`, `effectiveN` covered by `design_effect`, `effective_n` (MG-1083j, power group); `powerMcnemar` covered by `power_mcnemar` and `newcombeHalfwidth` by `newcombe_halfwidth` (MG-1083k, power group); the rest not in the oracle: Monte Carlo power on the product's stream and planning searches, no test result rests on them |
| experiment_stats.h | phi, phiInv, zOf, binomCdf, mean, median, finite, pySum, plainSum, pyRound6, equivalenceOutcome, effectRow | not in the oracle as separate methods: numeric and row helpers; the oracle has its own arithmetic |
| experiment_stats.h | PyRandom, RandomStream, drawIndices, drawClusterUnits, drawFlips, recordDraw, DrawRecordScope, PyInt | not in the oracle: random streams and CPython emulation; MG-1048 exact mode reads an index file instead |
| experiment_stats.h | validateMultiverse, specificationCurve, curveSvg, multiversePreregistered, analyseSpecificationRow, simCells, simReplication, runSimulation | not in the oracle: multiverse and coverage-simulation tooling |
| experiment_stats.h | registeredConstants, validatedMethods, methodBindings, referenceCall, checkReference, validatedMethodsDocument, normalizeEntryId, entryField, isPyNumber, pyNumber, pyRepr, pyFormatG, pyReprString, pyJsonDumps, pyFormatFixed, htmlEscape, pyStr, pyReprJson, sha256Text | not in the oracle: registry, formatting and I/O plumbing, not statistics |
| paired_stats.h | wilcoxonSignedRank (paired_stats) | covered: `wilcoxon_signed_rank_exact` |
| paired_stats.h | rankBiserial, bootstrapRankBiserial | `rankBiserial` covered by `rank_biserial` (MG-1919, same definition); `bootstrapRankBiserial` not in the oracle: percentile bootstrap; follow-up |
| paired_stats.h | holm (paired_stats) | covered by `holm` (MG-1048) through the same definition; compared three-way through `studio stats adjust` |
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

MG-1048 (S3): `bh_fdr` carries the Benjamini and Hochberg 1995 section 4 result (four rejections of the 15 p values)
and `icc_oneway` the Shrout and Fleiss 1979 Table 2 ICC(1,1) = .17 (tolerance published:2), both as quoted with their
citations in the MG-721 reference files; the papers were not opened in this session, so research may check them. Holm:
no worked example reached (hand goldens only). Bootstrap and BCa on fixed indices: hand-worked only, no published
table exists for given draws.

## Divergence

A difference between this oracle and the product, the MG-721 reference or a golden is classified as one of: product
defect, oracle defect, spec ambiguity. Engineering proposes the class with the written definition and the evidence;
research rules. An oracle defect is fixed only under a dated deviation entry, and every leg (goldens, planted rows,
parity) is rerun. No silent golden or oracle edit; no tolerance widening after a failure.
Differences found by the MG-1048 parity run are recorded with the proposed class in
`parity/divergences.json` (and `specs/1048-mg-1048-stats-oracle-adjustments-bootstrap-parity/evidence/divergences.md`)
until research rules; the parity test reports them KNOWN and fails when one agrees again (stale entry). Ruled entries
move to the `resolved` list of `parity/divergences.json` with the ruling.

## Contract rulings (research rulings 2026-12-10 section 21, a5 draft adopted)

- Wilson boundary (PD-01, PD-01b; product defect, fixed in the product and `stats.py`): "For `wilson_ci`, the lower
  bound at k = 0 is exactly 0 and the upper bound at k = n is exactly 1 (the score interval's limits at the boundary,
  Wilson 1927); implementations return these values directly, not as centre ± half-width, and parity compares them
  exactly." Goldens (0, 300), (300, 300), (0, 100), (10, 10), (0, 10); interior bounds keep rel:1e-12.
- Exact binomial at n = 0 (PD-02; spec ambiguity, adopted here): "When n = 0 (or k is outside 0..n) `exact_binomial`
  returns null for `p_two_sided`, `p_greater` and `p_less` with reason `no trials`; no p-value is defined without
  trials, and a null p enters a multiplicity family only as a not-run member (p = 1, never rejected)." This oracle
  refuses k > n as an argument error (exit 5) before the method runs.
- McNemar, stated beside it: "`exact_mcnemar` with no discordant pairs returns p = 1 (no evidence of a difference among
  observed pairs)."
- Reference provenance (MG-1083j F1): "MG-721 reference values marked `closed` are accurate to their stated tolerance,
  1e-6 absolute (stats.py TOLERANCE); Student-t tail values generated by `stats_reference.py` use Simpson integration
  plus a leading-order far tail and are accurate to about 1e-11 absolute. Parity and oracle goldens compare against
  exact closed forms or against the other programs, and compare against such generated values only at the stated
  1e-6." Three-way parity keeps rel 1e-10 for Student-t p values (it may be tightened, never widened).
- TOST conventions (contract text; `tost` stays in the not-in-oracle list until its coverage lands, `tost_paired`
  after the exact HL interval and before E63 or any primary use): "Equivalence is declared iff the 90% interval of the
  estimate lies strictly inside (-m, m) (and, for `tost_paired`, the larger one-sided Wilcoxon p is below 0.05 as
  well); difference is declared by the two-sided test or 95% interval named per variant; `equivalence_outcome` maps
  (different, equivalent) to the four fixed labels, margin printed with %g; a non-estimable input gives equivalent =
  different = false, outcome `inconclusive`, with a reason." The margin is in the estimate's own units, finite and
  greater than 0 (a correlation margin below 1, transformed by atanh); p < 0.05 is strict.

## Conventions

- Two-sided p for Wilcoxon, sign test and McNemar at 1/2: twice the smaller one-sided tail, capped at 1 (HWC 2014 §3.1).
- Two-sided p for the exact binomial and Fisher tests: sum of the probabilities no larger than the observed one times
  1 + 1e-7 (method of small p-values; the factor is the convention of R, secondary).
- Result field `n` of Wilcoxon and the sign test is the number of non-zero differences.
- Hodges-Lehmann (`hodges_lehmann`, `hodges_lehmann_ci`) keeps zero differences: they are in the Walsh list and in n.

## Status

Second review by research (r8-oracle-protocol-review-2.md, at 90fe769c0): S2, S4, S6, S7, S8 accepted; S1 accepted for
Newcombe and the HL interval, its BCa part closed by the S5 rows above; S3 anchors open (research supplies them).
