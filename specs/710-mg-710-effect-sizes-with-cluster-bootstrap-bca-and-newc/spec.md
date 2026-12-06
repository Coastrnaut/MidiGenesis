# Feature Specification: Effect sizes with cluster bootstrap, BCa and Newcombe intervals

**Feature Branch**: `feat/mg-708-722-stats-validity`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-710 (R6-124) Effect sizes every result row carries: Hodges-Lehmann shift,
matched-pairs rank-biserial with the count of zero differences beside it, paired and unpaired risk differences with
Newcombe intervals, conditional odds ratio for McNemar with an exact interval, Spearman and Kendall tau-b with
bootstrap intervals, and seed-vs-brief variance components (ICC(1)) for seed-variance claims; intervals by cluster
bootstrap that resamples the declared cluster (brief, song, workspace, album) and then its units, built on the
package's one resampling routine (quantile7 convention and the paired_stats zero rule); percentile intervals
(`percentile_bootstrap_ci`, `cluster_bootstrap_ci`); BCa for sensitivity only and, like the Newcombe intervals, not a
validated method id; 10,000 resamples, seed 20261203; every row states n units, n clusters, zeros and method.
Acceptance: values match hand-computed tables; a clustered planted table (8 clusters x 10 identical cases) gives the
wider clustered interval, not the case-level one; the zero count appears next to every rank-biserial value;
ctest governance.r6_stats_effects."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every result row carries an effect size with its interval and counts (Priority: P1)

An experiment analysis (scripts/experiments/eNN/analysis.py) reports its primary and secondaries as effect rows: the
estimate, the interval, the interval method, the number of units, the number of clusters and the number of zero
differences, so a reader of the result never meets a bare p-value or an effect without its sample.

**Why this priority**: the paper's claim reasons C13-R4, C14-R1 and C20-R3 rest on effect sizes with honest intervals;
a p-value alone hides the size and the sample.

**Independent Test**: the effect functions on small tables reproduce hand-computed values (and, where a published
worked example exists, the published one), and every row they return holds the six fields.

**Acceptance Scenarios**:

1. **Given** paired differences, **When** the analysis asks for the Hodges-Lehmann shift and the matched-pairs
   rank-biserial, **Then** both rows carry the estimate, a percentile bootstrap interval, n units, n clusters, the
   zero count and the method, and the rank-biserial row's zero count equals the number of zero differences.
2. **Given** two independent proportions, **When** the risk difference row is computed, **Then** the risk difference row carries Newcombe's hybrid score interval
   (1998 method 10), equal to the published Table II values of Newcombe 1998 for its four worked examples.
3. **Given** paired binary outcomes, **When** the paired rows are computed, **Then** the paired risk difference carries Newcombe's paired score interval and
   the McNemar conditional odds ratio b/c carries an exact (Clopper-Pearson) interval.
4. **Given** paired scores, **When** the correlation rows are computed, **Then** Spearman rho and Kendall tau-b rows carry percentile bootstrap intervals.
5. **Given** seeds nested in briefs, **When** the ICC(1) row is computed, **Then** the ICC(1) row carries the between-brief and within-brief variance
   components, equal to the Shrout and Fleiss 1979 ICC(1,1) on their published six-target table (0.17).

---

### User Story 2 - Clustered data get the wider clustered interval (Priority: P1)

When units are nested in a declared cluster (brief, song, workspace or album), the interval resamples clusters and
then units within each drawn cluster, so repeated cases of one cluster never count as independent evidence.

**Why this priority**: case-level intervals on clustered data are too narrow and overstate the evidence.

**Independent Test**: a planted table of 8 clusters x 10 identical cases gives a clustered interval wider than the
case-level percentile interval of the same 80 values.

**Acceptance Scenarios**:

1. **Given** the planted 8 x 10 table, **When** `cluster_bootstrap_ci` and `percentile_bootstrap_ci` run with the same
   seed, **Then** the clustered interval is strictly wider, and its row states n units 80 and n clusters 8.
2. **Given** one unit per cluster, **When** both intervals run with the same seed, **Then** the clustered interval equals the case-level interval for the same seed
   (the within-cluster draw of a one-unit cluster has one outcome).

---

### User Story 3 - BCa and Newcombe stay sensitivity figures (Priority: P2)

BCa intervals are available to show how much the interval would move, but no entry may report them (or a Newcombe
interval) as its validated result method.

**Why this priority**: the R6-127 validated method list names the methods an entry may report; adding unvalidated
ones silently would bypass the method gate.

**Independent Test**: the BCa row is labelled sensitivity, and the method ids `bca_ci`, `newcombe_*` are absent from
every entry's `Methods (R6-127 ids)` field.

**Acceptance Scenarios**:

1. **Given** a sample, **When** `bca_ci` runs, **Then** its row's method is `bca_ci (sensitivity only)` and
   bias-correction and acceleration are reported beside the interval.
2. **Given** the frozen experiments file, **When** its method fields are read, **Then** no entry lists `bca_ci` or a Newcombe interval in its methods.

### Edge Cases

- No units: estimate and interval are nan, counts 0, method stated; never an exception.
- All paired differences zero: rank-biserial 0 with zeros = n and a degenerate interval [0, 0].
- McNemar with c = 0: odds ratio infinite, upper limit infinite; b = 0: odds ratio 0, lower limit 0; b = c = 0: not
  estimable (nan) with the reason.
- Kendall/Spearman resamples where a side is constant: dropped from the interval and counted (`undefined`).
- ICC(1) with fewer than 2 clusters or no replicate within any cluster: nan with the reason; a negative estimate is
  reported as computed (never truncated to 0).
- Unbalanced clusters in ICC(1): the average cluster size n0 (one-way ANOVA) is used.

## Clarifications

### Session 2026-12-06

- Q: Where do the effect functions live? → A: In scripts/experiments/stats.py (one statistics package), beside the
  existing tests; no new module.
- Q: Are zero differences kept for the Hodges-Lehmann shift? → A: Yes: the shift is the median of all Walsh averages
  of the finite differences (Hollander and Wolfe); zero differences are dropped only for the rank-biserial and the
  test, and counted beside every row.
- Q: Which paired Newcombe interval? → A: Newcombe 1998 (paired data) method 10 with the plain phi correlation (no
  continuity adjustment), phi = 0 when its denominator is 0.
- Q: Does the refactor to one resampling routine change existing intervals? → A: No: the draw order is unchanged, so
  `bootstrap_ci`, `bootstrap_rank_biserial` and `spearman_bootstrap_ci` stay bit-identical to the C++ reference
  (governance.r6_stats_parity keeps passing).
- Q: Any provider, network or spend? → A: None; offline, 0 USD.
- Q: How does the clustered bootstrap compute the statistic of one resample? → A: It draws clusters with
  replacement, then units with replacement inside each drawn cluster, and applies the statistic to the flattened list
  of drawn units (pairs for correlations); a clustered resample has as many clusters as the table.
- Q: Which exact interval for the McNemar odds ratio? → A: The two-sided 95% Clopper-Pearson interval of b / (b + c)
  with equal tails (alpha / 2 each), mapped by p / (1 - p); it is conditional on b + c.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The package MUST give the Hodges-Lehmann shift for paired differences (median of the Walsh averages,
  interval by percentile bootstrap over the pairs) and for two independent samples (median of all pairwise
  differences, interval by percentile bootstrap that resamples each sample on its own).
- **FR-002**: The matched-pairs rank-biserial row MUST carry the zero-difference count beside the value.
- **FR-003**: The package MUST give the unpaired risk difference with Newcombe's hybrid score interval and the paired
  risk difference with Newcombe's paired score interval, both built on the package's Wilson limits.
- **FR-004**: The package MUST give the McNemar conditional odds ratio b/c with an exact interval from the
  Clopper-Pearson limits of b / (b + c).
- **FR-005**: The package MUST give Spearman rho and Kendall tau-b with percentile bootstrap intervals over pairs
  (clustered when clusters are declared).
- **FR-006**: The package MUST give ICC(1) from the one-way random-effects ANOVA with the between- and within-cluster
  variance components.
- **FR-007**: `percentile_bootstrap_ci` and `cluster_bootstrap_ci` MUST share the package's one resampling routine;
  the clustered form draws clusters with replacement and then units with replacement inside each drawn cluster and
  applies the statistic to the flattened drawn units; percentiles use quantile7.
- **FR-008**: `bca_ci` MUST be labelled sensitivity only; BCa and Newcombe ids MUST NOT be validated method ids of any
  entry.
- **FR-009**: Defaults MUST be 10,000 resamples, seed 20261203, level 0.95; every interval is two-sided with equal
  tails.
- **FR-010**: Every effect row MUST state effect, estimate, interval, level, method, n units, n clusters and zeros.

### Key Entities

- **Effect row**: {effect, estimate, interval [low, high], level, method, n_units, n_clusters, zeros, plus
  method-specific fields (resamples, seed, undefined, bias, acceleration, components)}.
- **Cluster table**: list of clusters, each a list of units (numbers, or pairs for correlations).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The four Newcombe 1998 Table II examples and the Shrout-Fleiss ICC(1,1) match to the published
  precision; every other effect matches an independent hand computation in the test (0 differences beyond 1e-9).
- **SC-002**: The planted 8 x 10 clustered table gives a strictly wider clustered interval than the case-level one.
- **SC-003**: 100% of rank-biserial rows carry the zero count; 100% of rows carry the eight fields.
- **SC-004**: governance.r6_stats_effects passes and writes `.autonomy/evidence/MG-710/effects-selftest.json`, and
  governance.r6_stats_parity still passes (bit-identical intervals).

## Assumptions

- Analyses (R6-090 and the eNN analyses) adopt the rows; this feature ships and tests the functions.
- The validated method list (R6-127) is unchanged; `percentile_bootstrap_ci` and `cluster_bootstrap_ci` are the
  method ids already used by the frozen entries.
