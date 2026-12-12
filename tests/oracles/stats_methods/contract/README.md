# Contract cases of mg_oracle_stats_methods (MG-1047, MG-1048, MG-1083j, MG-1083k, MG-1129)

What this is: hand-worked contract cases of the independent statistics oracle.
How to run it: nothing to run here; the test `oracle.stats_methods_contract` reads them (run with `ctest --preset
windows-msvc-release`).

- `goldens/<method>.json`: hand-worked cases (`{"method", "cases": [{"name", "args", "expect", "tol", "working",
  "published_anchor"}]}`), written before the oracle code. Each case shows its working: exact rational counting
  (sign vectors, binomial coefficients, hypergeometric counts) or the written closed form evaluated to 50 digits.
  Wilcoxon cases with at most 25 non-zero differences also carry `"cross_check": "polynomial"`.
- `planted/<name>.json`: a golden file with exactly one expected field changed and `"planted_field": "<case>.<field>"`;
  the contract requires `--check` to reject it naming that case and field.
- `invalid/<name>.json`: one refused case plus `"expect_exit": 5` and `"expect_field"`; the oracle must exit 5 and
  print `oracle stats methods: <case>: <field>: <reason>`.
- `indices/<name>.txt` (MG-1048): hand index matrices in the `mg.stats.indices/1` format (specs/1048-.../research.md
  R10): header `mg.stats.indices/1 resamples=<B> units=<n>` (or `clusters=<k>`), then B rows of 0-based indices; a
  cluster row is k groups `<cluster>: <unit> ...` separated by ` | `; `#` lines are comments. Exact-mode goldens name
  their matrix in `args.indices`, relative to the golden file. The `bad_*.txt` files feed the refusal cases. Lines are
  canonical (single spaces, no tab, no leading or trailing blank; dated amendment 2026-12-10, PROTOCOL.md), and
  `bad_noncanonical.txt` feeds the refusal of a double space.
- `pcg32_vector.txt` (MG-1048): seed, stream and the first output words of the PCG32 demo (O'Neill 2014); the contract
  runs `--pcg32` and compares.
- Mutation rows (MG-1048, in the contract driver): `--plant holm-step` must break the Holm goldens and
  `--plant index-off-by-one` the exact-mode percentile, cluster and BCa goldens.
- The MG-1048 goldens (`holm`, `bh_fdr`, `percentile_bootstrap_ci`, `cluster_bootstrap_ci`, `bca_ci`, `icc_oneway`)
  show the working as the intermediate values of the published definitions, evaluated in double precision in the same
  operation order the definition states; the BH 1995 and Shrout-Fleiss 1979 anchors are the values quoted with their
  citations in the MG-721 reference files (the papers were not opened in this session).
- Tolerance classes (declared per field before the first run, never widened): `exact`, `rel:1e-12` (closed forms,
  bisection, square roots), `rel:1e-10` (polynomial-method p values for 26..500 non-zero differences),
  `published:<d>` (absolute half a unit of the d-th decimal of a cited table; MG-1048 uses it once, for the
  Shrout-Fleiss .17); MG-1083j adds `rel:1e-10` for Student t p values (incomplete beta continued fraction) and
  `published:4` / `published:6` for the Student 1908 t and p as quoted in the MG-721 file.
- MG-1083j goldens (nine association and effect methods) show the working as exact fractions or 60-digit decimal
  evaluations of the closed forms (Student t by A and S 26.7.3/26.7.4, Clopper-Pearson by bisection on exact tails).
- MG-1083k goldens (`permutation_test_exact`, `power_mcnemar`, `known_groups_estimate`, `wilson_halfwidth`,
  `newcombe_halfwidth`, `spearman_halfwidth`) show the working as exact counts (sign vectors enumerated on integer-scaled
  differences; rational sums of trinomial cells with the exact one-sided or two-sided McNemar p) or 50-digit decimal
  evaluations of the closed forms; tolerances `exact` (counts and the dyadic permutation p) and `rel:1e-12`.
- MG-1129 goldens: `newcombe_paired_score` is Newcombe 1998 paired method 10 (corrected phi) on the rulings-36 Table III
  rows plus n = 0; `newcombe_paired_score_m8` (plain phi) keeps the five former cases, relabelled method 8, plus three
  Table III method-8 rows. Working: exact rationals for counts, proportions, the phi numerator and the margin product,
  60-digit decimal square roots, z = 1.959963984540054; each case names its printed Table III limits. The method-8 zero-width
  row (27, 0, 0, 27) is exactly 0 and uses `published:4` (double rounding of the Wilson limits leaves about 1e-17).
  `planted/newcombe_high.json` plants the method-8 upper limit into the method-10 case (a method mix-up);
  `planted/newcombe_m8_high.json` is the former planted file under the method-8 id.
- `manifest.sha256`: sha256 of the LF-normalised text of every case file, sorted by path. After adding or editing a case
  (with the reason in the commit), rewrite it with
  `cmake -DDIR=tests/oracles/stats_methods/contract -DMODE=write-manifest -P tests/oracles/stats_methods/StatsMethodsContract.cmake`.
