# Feature Specification: Independent stats oracle, part b: adjustments, bootstrap and parity (MG-1048, F33-b)

**Feature Branch**: `round8/mg-1047-1050-oracles`
**Created**: 2026-12-09
**Status**: Draft
**Input**: Round 8 plan F33-b (plan group G11): extend MG-1047's native stats oracle `mg_oracle_stats_methods` with
multiplicity adjustments and bootstrap intervals, then prove three-way parity (product, the pinned Python `stats.py`,
native oracle). Acceptance R8F33-AC04, AC05, AC06.

## Background

MG-1047 builds the native oracle for paired, exact and proportion methods. This feature adds Holm and
Benjamini-Hochberg adjustments and the percentile and cluster bootstrap intervals, each written from its published
source (Holm 1979; Benjamini and Hochberg 1995; Efron and Tibshirani for the percentile interval; the cluster resampling
definition of the MG-721 contract), and a parity run that puts the product and the old Python reference beside the
native oracle on every committed development, synthetic and planted case of those methods. `stats.py` stays as the
parity oracle (owner rule "Round 8 all C++"); `governance.r6_stats_parity` gains a native mode beside its Python mode.
The bootstrap exact mode consumes the index matrix the product exports (format fixed by MG-1042, F46 schema seam), so
the oracle checks the product's quantile arithmetic on the product's own draws without reproducing its generator.

## Clarifications

### Session 2026-12-09

- Q: Which index-matrix format does exact mode read while MG-1042 is not yet merged? → A: Exactly the format MG-1042
  fixes; the exact-mode goldens are written only after MG-1042 is merged into this branch (implement waits); no
  provisional format is invented.
- Q: Which quantile rule do the bootstrap intervals use? → A: The rule stated in the MG-721 contract text for
  `percentile_bootstrap_ci` and `cluster_bootstrap_ci`; the oracle's protocol quotes it with its source line, and the
  goldens' working applies it by hand.
- Q: How are the product's values obtained for parity without changing the product? → A: Through the product's
  existing command surfaces (`midigenesis_studio_core stats ...` and `mg_core_tests r6_stats_parity`), the same ones
  `governance.r6_stats_parity` uses.
- Q: How is a "planted wrong product value" made without editing the product? → A: The parity driver alters one
  recorded product result per method group in its own working copy before comparison (test-only), and both oracle legs
  must flag it.
- Q: Is BCa in scope? → A: (superseded by the next answer) No: the MG-721 reference ids have no BCa case.
- Q: Is BCa in scope after research's review? → A: Yes (research objection 2026-12-09 via PM; 400 USD design rev c
  §1.2, NS-10-1, readiness row E18): new method `bca_ci` for the paired mean difference, in exact mode (MG-1042 index
  matrix) and Monte Carlo mode, with the fixed percentile fallback below 20 non-zero paired differences (FR-015). It is
  removed from the not-in-oracle list, which keeps 8 ids.
- Q: How are BCa's normal functions written without product code? → A: (research objection 2026-12-09 via PM) The
  oracle's own Phi via the complementary error function of the C++ standard library and its own Phi^-1 by bisection on
  that Phi to a bracket of at most 1e-15 relative (or 200 halvings); cited Abramowitz and Stegun 26.2.2 and Efron 1987.
- Q: Which goldens does NS-10-1 require for BCa? → A: (research objection 2026-12-09 via PM) at least 4 exact-mode
  hand goldens: a case with exactly 19 non-zero differences (fallback, `method: "percentile_fallback"`), one with
  exactly 20 (full BCa, z0 and acceleration in the working), a z0-undefined case (every resample statistic on one side,
  fallback with reason), and an all-tied-differences case; one planted wrong BCa bound.
- Q: What if the product's BCa falls back at a different threshold? → A: (research objection 2026-12-09 via PM) The
  product is reported to fall back only below 2 units; that is a product finding recorded in the parity report with
  the cases it affects, never a parity tolerance change; three-way BCa parity covers only cases with at least 20
  non-zero differences, and the 2..19 band is listed as "differs by design, product finding".
- Q: How is BCa's Monte Carlo mode checked, given that no exact BCa distribution can be enumerated at 20 or more
  non-zero differences? → A: (process-correction clarify scan, research objection 2026-12-09 via PM) FR-004's
  exact-distribution tolerance does not apply to `bca_ci`; its Monte Carlo mode is checked by consistency: the oracle
  writes its own PCG32 draws as an index matrix in the MG-1042 format and exact mode on that matrix must give the same
  bounds exactly; BCa accuracy itself rests on the exact-mode hand goldens and three-way parity.
- Q: Where does `icc_oneway` go, and how is it defined? → A: (research interim ruling 2026-12-09 via PM: a 400 USD
  study method, with an unbalanced-cluster golden) In MG-1048, not MG-1047: it is a cluster method beside the cluster
  bootstrap and it has an MG-721 reference case, so it joins this feature's three-way parity. Definition (FR-016):
  one-way random-effects ICC(1) from the one-way ANOVA mean squares with the unbalanced group-size term n0 (Shrout and
  Fleiss 1979; McGraw and Wong 1996). It is removed from the not-in-oracle list.
- Q: What reason does the parity report give for the MG-721 ids the oracle does not implement? → A: (research interim
  ruling 2026-12-09 via PM) Research's ruling, verbatim in substance: `cluster_mean_t`, `spearman`,
  `mann_whitney_auc` "Round 8 follow-up after MG-1048: oracle now, follow-up feature"; `cohen_kappa`, `tost`,
  `permutation_test` "Round 8 follow-up after MG-1048: oracle before first primary use"; `kendall_tau_b` "no oracle"
  (FR-009). None of them is in this feature's scope.
- Q: Which build and data paths must the oracle avoid, beyond the current guard's rules? → A: (research interim
  criteria note 2026-12-09 via PM, provisional) The oracle sources and targets use no product compile definitions, no
  forced includes, no product include directories and read no product data files (only their own contract folder and
  the committed MG-721/D/S/P/capture case files named by the parity driver); the guard hardening for these gaps is a
  separate backlog row, not done here (FR-017).
- Q: How is the not-in-oracle list built? → A: (research protocol review 2026-12-09 via PM, S5) From two censuses: the
  MG-721 ids and the product's public statistics header declarations (`include/midigenesis/analysis/experiment_stats.h`
  and `paired_stats.h`, declarations only, the reading FR-012 allows), one line per product function: covered by
  which oracle method, or not covered with a reason. Known rows: the paired risk difference (covered by
  `newcombe_paired_score`), the exact HL interval (not covered: the oracle has the normal-approximation interval
  NS-10-1 names; follow-up), the percentile-bootstrap HL interval (not covered: follow-up), BCa (covered by `bca_ci`)
  (FR-009).
- Q: Who rules on a divergence between product, `stats.py` and the oracle? → A: (research protocol review 2026-12-09
  via PM, S4) The oracle protocol's Divergence section: engineering classifies each difference by the written
  definition as product defect, oracle defect or spec ambiguity and proposes it; research rules; an oracle defect is
  fixed only under a dated deviation entry and all legs rerun; goldens and oracle are never edited silently and no
  tolerance is widened (FR-018).
- Q: What does the protocol say about the Monte Carlo standard error? → A: (research protocol review 2026-12-09 via PM,
  S9) The SE formula is frozen as declared before any run, and the 0.02 x width floor is stated as the binding term
  (FR-004).
- Q: Which goldens need a published anchor? → A: (research protocol review 2026-12-09 via PM, S3) At least one cited
  published value per method group, with source and table or page in its `citation`: adjustments (Holm 1979's worked
  example), ICC (Shrout and Fleiss 1979 Table 2, ICC(1,1) = .17); for bootstrap and BCa on fixed indices no published
  table exists, so their goldens are hand-worked and say so; a source the author cannot read is never cited as read
  (the golden says "not reached" and the gap is reported to research) (FR-005).

### Session 2026-12-10 (research rulings 2026-12-10 section 21, a5 draft adopted; applied on round8/r8-rulings-a5a7)

- Q: How are the Wilson limits at k = 0 and k = n compared (divergence PD-01, k = 0, n = 300: product and `stats.py`
  2^-60, oracle 0)? → A: Product defect (numerical, no decision effect). "For `wilson_ci`, the lower bound at k = 0 is
  exactly 0 and the upper bound at k = n is exactly 1 (the score interval's limits at the boundary, Wilson 1927);
  implementations return these values directly, not as centre ± half-width, and parity compares them exactly." The
  k = n analogue (k = n = 10, 0.9999999999999999, which passed rel:1e-12 only) is recorded as PD-01b. No tolerance is
  widened and no absolute floor is added; product and `stats.py` gain the two boundary branches together (FR-019).
- Q: What is the exact binomial p at n = 0 (PD-02: product and `stats.py` null, oracle 1.0)? → A: Spec ambiguity,
  resolved for null. "When n = 0 (or k is outside 0..n) `exact_binomial` returns null for `p_two_sided`, `p_greater`
  and `p_less` with reason `no trials`; no p-value is defined without trials, and a null p enters a multiplicity family
  only as a not-run member (p = 1, never rejected)." Beside it: "`exact_mcnemar` with no discordant pairs returns p = 1
  (no evidence of a difference among observed pairs)." The oracle adopts the input-domain rule (the PD-03 pattern;
  independence covers the algorithm, not the contract's domain rule); the oracle keeps refusing k > n as an argument
  error (exit 5) (FR-020).
- Q: The first clarification required "exactly the format MG-1042 fixes; no provisional format is invented", but R10
  found that MG-1042 fixes no index export. Which format does exact mode read? → A: Dated amendment (2026-12-10,
  replaces that answer): `mg.stats.indices/1` as defined in research.md R10 is accepted as the oracle's input format,
  with these conditions: cluster indices refer to the non-empty clusters in input order (an input with empty clusters
  is mapped by dropping them first, as the product does) and unit indices to that cluster's own unit list; the format
  carries draws, not statistics, so the consumer applies the method's own undefined-resample rule; canonical bytes
  (single spaces, no tab, no leading or trailing blank; LF in the hashed form) are required and a non-canonical line is
  refused (exit 5); the optional `data_sha256` header key waits for `/2` (no product consumer has been written, and the
  oracle does not yet compute a canonical units hash). Product percentile, cluster and BCa bounds are not called
  "oracle-checked" in any report until the product exports its own draws in this format (follow-up: a product
  `--export-indices FILE`, before any bootstrap bound is a primary) (FR-021).
- Q: How do parity and goldens treat MG-721 generated reference values (MG-1083j F1, `cluster_mean_t` `clusters_0`,
  low by relative 3.80e-10)? → A: Reference-data precision. The reference file stays unchanged; three-way parity keeps
  rel 1e-10 for Student-t p values; MG-721 generated values are compared only at their stated class (`closed` = 1e-6
  absolute); oracle Student-t goldens are closed-form hand values, never an MG-721 generated tail (PROTOCOL.md,
  reference provenance).
- Q: What TOST conventions does the contract state? → A: "Equivalence is declared iff the 90% interval of the estimate
  lies strictly inside (-m, m) (and, for `tost_paired`, the larger one-sided Wilcoxon p is below 0.05 as well);
  difference is declared by the two-sided test or 95% interval named per variant; `equivalence_outcome` maps
  (different, equivalent) to the four fixed labels, margin printed with %g; a non-estimable input gives equivalent =
  different = false, outcome `inconclusive`, with a reason." Written in PROTOCOL.md as contract text only; `tost` stays
  in the not-in-oracle list (oracle coverage is MG-1083j or a follow-up; `tost_paired` waits for the exact HL interval
  and comes before E63 or any primary use).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Multiplicity adjustments (Priority: P1)

A reviewer needs an independent check of Holm and Benjamini-Hochberg adjusted p-values and rejection counts, including
unsorted input and tied p-values.

**Why this priority**: AC04; adjusted p decides which findings an experiment reports.

**Independent Test**: CTest `oracle.stats_methods_contract` adjustment goldens and planted rows.

**Acceptance Scenarios**:

1. **Given** Holm's own worked example and hand families (unsorted p, tied p, all equal, one p, p = 1), **When** the
   oracle adjusts them at the stated alpha, **Then** the adjusted p (in input order) and the rejection count match the
   hand values exactly to the printed digits.
2. **Given** the same for Benjamini-Hochberg (step-up, monotone from the largest p, capped at 1), **Then** the values
   match.
3. **Given** a planted step error (Holm multiplier m - i instead of m - i + 1, enabled by a test-only switch), **When**
   the goldens run, **Then** at least one adjustment golden fails.
4. **Given** an empty family, a p outside [0, 1] or a non-number, **Then** the oracle refuses with exit 5 naming the
   field.

---

### User Story 2 - Bootstrap intervals (Priority: P1)

A reviewer needs the bootstrap intervals checked two ways: exactly on the product's exported resample indices, and
statistically with the oracle's own generator.

**Why this priority**: AC05; bootstrap intervals carry most experiment estimates.

**Independent Test**: CTest `oracle.stats_methods_contract` bootstrap goldens; `oracle.stats_bootstrap_mc`.

**Acceptance Scenarios**:

1. **Given** a hand index matrix (few resamples, small units list) in the exported index format, **When** the oracle
   computes the percentile interval in exact mode, **Then** the bounds equal the hand values exactly (quantile rule of
   the MG-721 contract).
2. **Given** a hand cluster case (clusters of unequal size, an empty-cluster refusal), **Then** the cluster interval
   matches the hand values in exact mode.
3. **Given** the MG-721 reference cases with an exact distribution (small n, all resamples enumerable), **When** the
   oracle runs in Monte Carlo mode with its own generator (PCG32, written from the published paper and checked against
   the paper's test vector) and 200,000 resamples, **Then** each bound lies within the predeclared tolerance of the
   exact-distribution quantile.
4. **Given** a planted off-by-one index (indices read 1-based, test-only switch), **When** the exact-mode goldens run,
   **Then** at least one fails.
5. **Given** an index matrix with an out-of-range index, a wrong row length or a malformed header, **Then** the oracle
   refuses with exit 5.
6. **Given** a hand BCa case with exactly 20 non-zero paired differences and its index matrix, **When** the oracle
   computes `bca_ci` in exact mode, **Then** z0, the acceleration and both bounds equal the hand working; **and Given**
   exactly 19 non-zero differences, **Then** the result is the percentile interval of the same resamples with
   `method: "percentile_fallback"` (research objection 2026-12-09 via PM).

---

### User Story 3 - Three-way parity and the native mode (Priority: P2)

The owner wants the product, the old Python reference and the native oracle compared on every committed case of the
oracle's methods before research can rule on retiring `stats.py`.

**Why this priority**: AC06; the evidence research needs for the retirement ruling.

**Independent Test**: CTest `governance.r6_stats_parity_native`.

**Acceptance Scenarios**:

1. **Given** every MG-721 reference case and every committed development, synthetic and planted case (the MG-721
   D/S/P sets, the runtime pins and the committed R7 captures) of the 17 oracle methods (MG-1047's 11 and this feature's
   6; 13 of them have MG-721 reference cases; `clopper_pearson_ci`, `hodges_lehmann_ci`, `newcombe_paired_score` and
   `bca_ci` have none and are compared on their D/S/P, pin and capture cases only, BCa only where at least 20
   differences are non-zero), **When** the three
   programs compute them, **Then** all three agree within the per-method tolerance declared in this spec: exact for
   counts, decisions and discrete p; at most 4 ULP or relative 1e-12 (whichever is larger) for continuous values;
   exact on fixed indices for the percentile and cluster bootstrap, relative 1e-12 for `bca_ci` on fixed indices
   (normal-function steps).
2. **Given** a planted wrong product value per method group, **When** the parity runs, **Then** both the Python and
   the native comparison flag it.
3. **Given** a CPython other than the pinned one, **When** the native mode runs, **Then** the product-versus-native
   comparison still runs and the Python leg is reported Not Run (the existing rule), never passed.
4. **Given** the MG-721 ids the oracle does not implement (7 ids: `cluster_mean_t`, `cohen_kappa`, `kendall_tau_b`,
   `mann_whitney_auc`, `permutation_test`, `spearman`, `tost`) and every public product statistics function, **Then**
   the parity report lists each as covered (by which oracle method) or "not in the oracle" with a reason (FR-009), so
   no method is silently uncovered; the list is the one in `tests/oracles/stats_methods/PROTOCOL.md` "Not in the
   oracle" and names at least `bcaCi`, the percentile fallback below 20 non-zero differences, the percentile-bootstrap
   HL and `hlExactInterval`.

### Edge Cases

- Ties in p: Holm and BH keep input order for equal p (stable by original index); adjusted values for tied inputs are
  equal.
- BH monotonicity: adjusted p never decreases with rank and never exceeds 1.
- Bootstrap with one unit, or all units equal: interval collapses to the value.
- The index export format not yet merged from MG-1042: implement waits (stated in Assumptions); exact mode goldens use
  the format as MG-1042 fixes it, written after MG-1042 is merged.
- Monte Carlo failure: a bound outside the tolerance is a finding, never a tolerance change.
- Any three-way difference: classified and ruled under FR-018, never resolved by editing a golden or the oracle
  silently.

## Requirements *(mandatory)*

### Acceptance-to-test map

| Acceptance | Test (CTest) |
|---|---|
| R8F33-AC04 Holm/BH, unsorted and tied p, planted step error | `oracle.stats_methods_contract` |
| R8F33-AC05 bootstrap exact on exported indices, off-by-one mutant | `oracle.stats_methods_contract` |
| R8F33-AC05 Monte Carlo with own generator, predeclared tolerance | `oracle.stats_bootstrap_mc` |
| R8F33-AC06 three-way parity, native mode | `governance.r6_stats_parity_native` |
| Independence (R1, R5) | `governance.oracle_independence` |

### Functional Requirements

- **FR-001**: The oracle adds `holm` and `bh_fdr` with the MG-721 argument and result names, adjusted p in input order,
  rejection count at the given alpha; ties are ordered by original index.
- **FR-002**: The oracle adds `percentile_bootstrap_ci` and `cluster_bootstrap_ci` in two modes: exact (reads an index
  matrix in the `mg.stats.indices/1` format, FR-021) and Monte Carlo (own generator, given seed and resample count).
- **FR-003**: The Monte Carlo generator is PCG32 written from the published paper, verified against the paper's
  published output for its stated seed; it shares no code or constant with the product generator.
- **FR-004**: Tolerances, declared here before any run: exact-mode bounds exact; Monte Carlo bounds within
  max(0.02 x interval width, 3 x the Monte Carlo standard error of the quantile) of the exact-distribution quantile at
  200,000 resamples with seed 20261209 and stream 54; parity as in US3 #1.
- **FR-005**: Goldens, at least one per group anchored to a cited published value where one exists (S3), and hand goldens (at least 6 adjustment, 6 bootstrap exact, 4 BCa exact, 3 ICC per the clarifications) written before the code, with working, pinned by
  the contract manifest; planted wrong expectations per group.
- **FR-006**: Test-only mutation switches `holm-step` and `index-off-by-one` exist and each breaks at least one golden.
- **FR-007**: A three-way parity driver compares product, `stats.py` on the pinned CPython and the native oracle on all
  committed cases of the 17 oracle methods, with one parity log and one mutation log per method group in the feature's
  evidence folder.
- **FR-008**: `governance.r6_stats_parity_native` is registered beside `governance.r6_stats_parity` (which stays
  unchanged); it reports Not Run for the Python leg on an unpinned CPython and still fails on a product-versus-native
  difference.
- **FR-009**: The parity report lists every MG-721 id not implemented by the oracle (7) with research's ruling as the
  reason: `cluster_mean_t`, `spearman`, `mann_whitney_auc` (Round 8 follow-up after MG-1048, oracle now); `cohen_kappa`,
  `tost`, `permutation_test` (Round 8 follow-up after MG-1048, oracle before first primary use); `kendall_tau_b` (no
  oracle); plus one line per public product statistics function (declarations of `experiment_stats.h` and
  `paired_stats.h`), covered by a named oracle method or not covered with a reason (research protocol review S5), as
  listed in `tests/oracles/stats_methods/PROTOCOL.md` "Not in the oracle"; that list names at least `bcaCi`, the
  percentile fallback below 20 non-zero differences, the percentile-bootstrap HL (`hodgesLehmann`) and
  `hlExactInterval` (not covered: `hodges_lehmann_ci` is the normal-approximation interval, not its counterpart)
  (research second review 2026-12-09); and the BCa fallback-band product finding (FR-015).
- **FR-018**: The oracle protocol (`tests/oracles/stats_methods/PROTOCOL.md`, shared with MG-1047) carries a
  Divergence section (research protocol review 2026-12-09 via PM, S4): classes product defect, oracle defect, spec
  ambiguity; engineering proposes the class with the written definition; research rules; an oracle defect needs a
  dated deviation entry and a rerun of every leg; no silent golden or oracle edit; no tolerance widening. The protocol
  also states that the Monte Carlo SE formula is frozen and the 0.02 x width floor is the binding term (S9).
- **FR-016**: `icc_oneway` (research interim ruling 2026-12-09 via PM): args `groups` (list of lists of numbers, the
  MG-721 name), result `icc`; with k groups, sizes n_i, N = sum n_i: MSB = sum n_i (mean_i - grand)^2 / (k - 1), MSW =
  sum sum (x - mean_i)^2 / (N - k), n0 = (N - sum n_i^2 / N) / (k - 1), icc = (MSB - MSW) / (MSB + (n0 - 1) MSW);
  refused (exit 5) with fewer than 2 groups, an empty group or N = k; `icc` null with a reason when the denominator is
  0. Goldens: the Shrout and Fleiss 1979 Table 2 data (published .17, tol published:2), the same data hand-worked to
  relative 1e-12, and at least one unbalanced-cluster case hand-worked; one planted wrong `icc`.
- **FR-017**: The oracle's sources and CMake target use no product compile definitions, forced includes or product
  include directories and read no product data files; only the parity driver reads committed case files.
- **FR-015**: `bca_ci` (research objection 2026-12-09 via PM; Efron 1987; Efron and Tibshirani 1993 §14.3): args
  `diffs` (paired differences, the statistic is their mean), `level` (0.95 default), and either an index matrix (exact
  mode, `mg.stats.indices/1`, FR-021) or `seed` and `resamples` (Monte Carlo mode, FR-003). If fewer than 20 differences are non-zero
  the result is the percentile interval of the same resamples (FR-014 rule) with `method: "percentile_fallback"` and
  the reason. Otherwise z0 = Phi^-1(#{theta* < theta_hat} / B), falling back the same way with reason "z0 undefined"
  when that proportion is 0 or 1; acceleration a = sum((m - theta_(i))^3) / (6 (sum((m - theta_(i))^2))^1.5) over the
  jackknife leave-one-out means theta_(i) with m their mean, a = 0 when the denominator is 0; alpha_k = Phi(z0 + (z0 +
  z_k) / (1 - a (z0 + z_k))) for z_k = Phi^-1(alpha/2) and Phi^-1(1 - alpha/2); bounds are the FR-014 quantiles at
  alpha_1 and alpha_2. Result fields `estimate`, `low`, `high`, `z0`, `acceleration`, `nonzero`, `method`. Tolerance:
  exact mode relative 1e-12 (Phi and Phi^-1 involved); Monte Carlo mode equal to exact mode on its own exported draws.
- **FR-013**: The product's values come only from its existing command surfaces (`midigenesis_studio_core stats`,
  `mg_core_tests r6_stats_parity`); planted wrong product values are made in the driver's working copy of the product
  results, never in the product.
- **FR-014**: The bootstrap intervals use the quantile rule of the MG-721 contract text, quoted in the oracle protocol.
- **FR-010**: The independence guard covers the new sources (no product headers, no shared 8+ digit constants with the
  product stats files, protocol updated); guard edits follow MG-1047's (S18).
- **FR-011**: No change under `src/`, `include/`, `scripts/experiments/` (stats.py kept) or the MG-721 reference files,
  except the FR-019 boundary branches (amended 2026-12-10, research rulings section 21: the product's `wilson` and its
  float-k copy in the power helpers, and `stats.py` `wilson`, changed together and nothing else).
- **FR-019** (research rulings 2026-12-10 section 21, PD-01/PD-01b): `wilson_ci` returns low = 0 exactly at k = 0 and
  high = 1 exactly at k = n (n > 0) in the product, `stats.py` and the oracle; the wilson goldens include (0, 300),
  (300, 300), (0, 100) and (10, 10) and every wilson boundary field (golden and parity row) has tolerance `exact`;
  interior bounds keep rel:1e-12. A planted product check (core.r7_stats_proportion) asserts the exact boundaries.
- **FR-020** (PD-02): `exact_binomial` at n = 0 gives null `p_two_sided`, `p_greater`, `p_less` with reason
  `no trials` in all three programs; golden `n_zero`; `exact_mcnemar` with b + c = 0 stays p = 1 (stated in PROTOCOL.md).
  `parity/divergences.json` lists no open divergence once PD-01, PD-01b and PD-02 are resolved; the rulings are kept in
  its `resolved` list.
- **FR-021** (dated amendment 2026-12-10, R10): the index-matrix format is `mg.stats.indices/1` with the conditions of
  the 2026-12-10 clarification (non-empty cluster index space, undefined-resample rule, canonical bytes refused
  otherwise, `data_sha256` deferred to `/2`); invalid case `index_noncanonical` exits 5.
- **FR-012**: The author does not read the product's stats sources or `stats.py` bodies while writing the methods
  (MG-1047 FR-016 rule), only cited sources and the MG-721 contract text. The parity driver calls `stats.py` and the
  product only through the command lines the existing `governance.r6_stats_parity` test uses (reading that test file
  for its call surface is allowed; it is not a method body).

### Key Entities

- **Index matrix**: resample indices in `mg.stats.indices/1` (FR-021): resample count, row length, indices; hand
  matrices today, the product's own draws once it exports them.
- **Parity case**: method, case source (MG-721 / D / S / P / pin), three results, tolerance class, verdict.
- **Mutation switch**: name, the golden(s) it must break.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of at least 19 hand goldens match; 100% of planted expectations rejected.
- **SC-002**: 2 of 2 mutation switches caught; every Monte Carlo bound within its declared tolerance.
- **SC-003**: 100% of committed cases of the 17 methods (BCa: cases with at least 20 non-zero differences) agree three-way within tolerance; non-implemented MG-721 ids
  listed with reasons.
- **SC-004**: Planted wrong product values caught by both oracles, one per method group.
- **SC-005**: No diff under FR-011 folders other than the FR-019 boundary branches (the parity driver's logs go to the feature evidence folder only); contract within 300 s, Monte Carlo within 600 s, parity within 900 s (no
  timing measured while experiment runs use the machine).

## Assumptions

- Implement waits for MG-1042 (index export format) and MG-1047 (oracle target and guard) in this branch.
- The pinned CPython (`tests/r6/stats/r7/pins/crt.json`) is installed for the Python leg; otherwise the leg is Not Run.
- Research's R7 review of the protocol happens before implement (shared with MG-1047).
- tests/governance/CMakeLists.txt is edited after MG-1048's predecessors there (S11) and before MG-1050 (which expects no
  edit).
- Builds and tests only through the token wrappers, below normal priority.
