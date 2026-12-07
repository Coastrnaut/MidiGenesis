# Feature Specification: `studio stats association` (Spearman, Kendall, ICC, AUC, Cliff's delta, kappa, cluster mean t, matrices)

**Feature Branch**: `feat/mg-898-902-stats-parity-1` (spec directory `901-mg-901-studio-stats-association`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-901, Round 7 group G7a (Stats parity I), predecessor MG-898 (the determinism base; the MG-899 bootstrap
engine is on the same branch). Scope and acceptance: docs/lab/engineering/rounds/round7/round7-plan.md section 6,
MG-901; research conditions (a) and (e) (Spearman, ICC, Mann-Whitney AUC, kappa, cluster mean t are among the methods
an entry may use only after its stats feature passes); docs/lab/paper/v2/equivalence-checklist.md section 1
(conditions 7 and 9).

## Clarifications

### Session 2026-12-07

Autonomous run (CLAUDE.md "never stop a run to ask"): each question is answered with the recommended default and
recorded here as a reversible lead decision.

- Q: Which kappa ratings are accepted, given that stats.py orders categories by their text form? → A: All strings or
  all JSON integers (booleans and floats refused, exit 2); categories are ordered by `str(x)` as stats.py does, so
  integer 10 sorts before 2 (FR-005).
- Q: When is the bootstrap `row` of spearman and kendall computed, given that it costs 10,000 resamples? → A: Only
  with `interval: true` or with `pair_clusters`; the plain call returns `estimate` and `n` only (FR-002).
- Q: What does `n` hold for spearman and kendall when x and y differ in length? → A: The number of (x, y) pairs
  stats.py zips, min(len(x), len(y)); the estimate is then null as stats.py returns nan (FR-002, Edge Cases).
- Q: What shape does `songs` take for known groups? → A: A list with one `[high_values, low_values]` pair per song in
  song order; stats.py's song label is not used by its computation, so none is needed (FR-004).
- Q: What happens when both `table` and `records`, or both `high/low` and `songs`, are given? → A: Exit 2: exactly one
  input shape per method (FR-012).
- Q: How are params and result keys declared that the studio catalog schema subset cannot type (null entries, mixed
  shapes, exclusive bounds)? → A: (reversible lead decision, 2026-12-07, after the first full Release suite) The
  subset allows one type per value and no exclusive bounds. Inline `--params` use single-typed schemas (bounds as
  minimum/maximum; the open interval (0, 1) is still enforced by the command, exit 2); null or non-numeric list
  entries, integer kappa labels go in a `--data FILE`, which is merged after schema validation and handled as stats.py
  does; nullable or mixed-shape result keys are named in the output schema description under "Keys outside the schema
  subset", and the condition 9 key-presence check of the cli test reads that list as well as the declared properties.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One command gives every association result an analysis needs (Priority: P1)

An experiment script has paired values, values grouped in clusters, two groups to compare, two raters' labels, or a
song-by-metric table. It needs Spearman's rho or Kendall's tau-b (with a bootstrap interval when asked), ICC(1),
the Mann-Whitney AUC or Cliff's delta (per song with a song-cluster interval), Cohen's kappa, the cluster mean t test,
or the Spearman matrix with its effective number, redundancy clusters and the multitrait-multimethod summary, with
exactly the numbers stats.py gives.

**Why this priority**: entries that use these methods migrate only after this command reproduces stats.py.

**Independent Test**: `studio stats association` on synthetic inputs returns the stats.py values (governance parity)
and the committed real captures (cli test).

**Acceptance Scenarios**:

1. **Given** `{"method": "spearman", "x": [...], "y": [...]}`, **When** the command runs, **Then** `estimate` equals
   `stats.spearman(x, y)`; with `"interval": true` the `row` equals `stats.spearman_row(x, y)` at the given resamples,
   seed and level; `kendall` likewise with `kendall_tau_b` and `kendall_row`.
2. **Given** `{"method": "icc", "groups": [[...], ...]}`, **When** the command runs, **Then** `row` equals
   `stats.icc1(groups, resamples, seed, level)`.
3. **Given** `{"method": "auc", "high": [...], "low": [...]}`, **When** the command runs, **Then** `estimate` equals
   `stats.auc_mann_whitney(high, low)` (`cliff`: `stats.cliffs_delta`); with `songs` (per song a pair of high and low
   lists) the `known_groups` block equals `stats.known_groups`.
4. **Given** `{"method": "kappa", "rater1": [...], "rater2": [...]}`, **When** the command runs, **Then** `kappa`
   equals `stats.cohen_kappa`.
5. **Given** `{"method": "cluster_mean_t", "clusters": [[...], ...], "mu": 0.1}`, **When** the command runs, **Then**
   `test` equals `stats.cluster_mean_t(clusters, mu)`.
6. **Given** `{"method": "matrix", "table": {metric: {song: value}}, "effective_number": true}`, **When** the command
   runs, **Then** `matrix` equals `stats.correlation_matrix(table)`, `effective_number` equals
   `stats.effective_number(metrics, rho)`, `linkage` equals `stats.average_linkage(metrics, rho)` and `clusters`
   equals `stats.clusters_at(metrics, rho)`; with `"ci": true`, `effective_number_ci` equals
   `stats.effective_number_ci(table)`; `{"method": "mtmm", "table", "traits", "methods"}` gives `stats.mtmm`.

---

### User Story 2 - The port reproduces the validation fixtures before anything uses it (Priority: P1)

**Why this priority**: research condition (a): no window in which a bound method id lacks a validated function.

**Independent Test**: `core.r7_stats_association` checks the library against every case of the reference files
spearman, kendall_tau_b, icc_oneway, mann_whitney_auc, cohen_kappa and cluster_mean_t with the stats.py check rule;
`governance.r6_stats_parity` compares the command with stats.py on every one of those cases plus synthetic cases.

**Acceptance Scenarios**:

1. **Given** the six reference files, **When** `core.r7_stats_association` runs, **Then** every expected output is met
   within the case tolerance and the method ids match VALIDATED_METHODS.
2. **Given** the reference and synthetic cases, **When** `governance.r6_stats_parity` runs, **Then** every field of the
   command result equals the stats.py output exactly (same bits, same int/float type, NaN and infinities as null), and
   a planted perturbation is reported.

---

### User Story 3 - Ties, constant columns, missing values and bad input are handled as stats.py does (Priority: P2)

**Independent Test**: cli cases for constant sides, a constant or mostly unknown metric, one cluster and refusals.

**Acceptance Scenarios**:

1. **Given** a constant x, **When** Spearman runs, **Then** the estimate is null (undefined), never 0.
2. **Given** a table with a constant metric and a metric unknown on more than 20% of songs, **When** the matrix runs,
   **Then** both are listed under `excluded` with the stats.py reasons and shares.
3. **Given** an unknown method, an unknown param, a param of another method, x and y of different types, or ratings
   that are neither all strings nor all integers, **When** the command runs, **Then** it exits 2.

### Edge Cases

- x and y of different lengths: stats.py returns undefined (null), not an error.
- Ties: mid-ranks as stats.py `_ranks` (stable order of equal values).
- One cluster or no replicate within clusters (ICC): the stats.py row with reason "fewer than 2 clusters or no
  replicate within a cluster".
- Fewer than 2 clusters or no variation between cluster means (cluster mean t): the stats.py reasons.
- No items (kappa): reason "no items"; one category: reason "expected agreement 1 (one category)".
- An undefined rho in the matrix counts as distance 1 in the linkage and as 0 in the eigenvalues (stats.py).
- Fewer than 2 songs in known groups: interval null with the stats.py reason.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio stats association` MUST take `method` (spearman, kendall, icc, auc, cliff, kappa, cluster_mean_t,
  matrix, mtmm) and that method's inputs through `--params` or a `--data FILE` object, on both studio hosts, without a
  song.
- **FR-002**: spearman and kendall MUST return `estimate` (stats.py spearman or kendall_tau_b of x and y) and `n`
  (min(len(x), len(y))); with
  `interval: true` or `pair_clusters` (per cluster, lists of [x, y] pairs; stats.py `clusters=`) also `row` (stats.py spearman_row or kendall_row at
  `resamples` (default BOOTSTRAP_RESAMPLES), `seed` (default BOOTSTRAP_SEED) and `level` (default 0.95), which icc,
  known groups and effective_number_ci use too).
- **FR-003**: icc MUST return `row` (stats.py icc1 of `groups`).
- **FR-004**: auc and cliff MUST return `estimate` (stats.py auc_mann_whitney or cliffs_delta of `high` and `low`);
  given `songs` instead, `known_groups` (stats.py known_groups, both AUC and Cliff's delta rows).
- **FR-005**: kappa MUST return `kappa` (stats.py cohen_kappa of `rater1` and `rater2`); ratings MUST be all strings or
  all integers.
- **FR-006**: cluster_mean_t MUST return `test` (stats.py cluster_mean_t of `clusters` and `mu`, default 0.0).
- **FR-007**: matrix MUST return `matrix` (stats.py correlation_matrix of `table` at `max_unknown`, default
  MAX_UNKNOWN_SHARE, Pearson matrix with `pearson: true`); with `effective_number: true` also `effective_number`,
  `linkage` and `clusters` (at `min_abs_rho`, default REDUNDANT_RHO); with `ci: true` also `effective_number_ci`. A
  `records` list (rows {song, metric, value}) MAY replace `table` and is turned into song means as stats.py song_means.
- **FR-008**: mtmm MUST return `mtmm` (stats.py mtmm of `table` or `records`, `traits` and `methods`).
- **FR-009**: Every number MUST equal its stats.py counterpart bit for bit on the primary platform; int and float types
  MUST match; NaN and infinities null; undefined correlations stay null, never 0.
- **FR-010**: The library MUST reproduce every case of the reference files spearman, kendall_tau_b, icc_oneway,
  mann_whitney_auc, cohen_kappa and cluster_mean_t (`core.r7_stats_association`).
- **FR-011**: `governance.r6_stats_parity` MUST compare the command with stats.py on every reference case of these
  methods and on synthetic cases (ties, constant sides, different lengths, clusters, matrix exclusions, effective
  number, linkage ties, MTMM with 3 traits and 2 methods), field by field, with a planted perturbation.
- **FR-012**: Unknown methods or params, params of another method, x or y with a non-numeric or non-finite entry,
  ratings that are not all strings or all integers, two input shapes for one method (table and records, high/low and
  songs, x/y and clusters), a table that is not {metric: {song: number or null}} (booleans count as 1 and 0, as Python `float(True)`),
  resamples below 1, a negative seed, a level outside (0, 1) and max_unknown or min_abs_rho outside [0, 1] MUST exit 2
  `studio.usage.params`; an unreadable data file exits 2 `studio.usage.data`; an error stats.py would raise during the computation exits 1
  `studio.stats.oracle_error` with its message, never an invented value.
- **FR-013**: A registered constant given another value (BOOTSTRAP_RESAMPLES, BOOTSTRAP_SEED, MAX_UNKNOWN_SHARE,
  REDUNDANT_RHO) MUST be listed in `overrides` (MG-898 FR-011).
- **FR-014**: The command MUST be in the studio catalog for both hosts (closed params schema, result schema
  mg.stats.association/1, side effect read, exit codes 0, 1 and 2, executed examples), with catalog docs and the
  studio.py client wrapper regenerated by their generators.
- **FR-015**: (condition 9) every result key MUST appear in at least one committed capture from the real studio on
  synthetic input; the key-presence check of `cli.r7_stats_association` fails for a schema key no capture contains.
- **FR-016**: stats.py and its bindings MUST stay unchanged; the code stays in the Qt-free, network-free core and uses
  no standard-library random distribution.

### Key Entities

- **Association input**: method, its data (x/y, clusters of pairs, groups, high/low, songs, raters, clusters, table or
  records, traits, methods) and options (interval, resamples, seed, level, mu, max_unknown, pearson,
  effective_number, ci, min_abs_rho).
- **Association result** (mg.stats.association/1): schema, method, overrides and the method's blocks of FR-002..FR-008.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the reference cases of the six methods pass in `core.r7_stats_association`.
- **SC-002**: 100% of compared fields are identical between the command and stats.py in `governance.r6_stats_parity`,
  and the planted perturbation is reported.
- **SC-003**: Both hosts match the committed captures, every result-schema key appears in a capture, every refusal
  exits 2.
- **SC-004**: A 10-metric by 40-song matrix with effective number and linkage finishes in under 5 seconds on the
  development machine.
- **SC-005**: `ctest -R "^(core\.r7_stats_association|cli\.r7_stats_association|governance\.r6_stats_parity)$"` passes.

## Assumptions

- The MG-898 base and the MG-899 shared numerics and bootstrap engine are on the branch.
- Data enters through `--params` or `--data FILE` (`--input` is the song option; MG-898 decision D6). The plan's
  `--table T`, `--matrix`, `--effective-number` and `--clusters` are the `table` param (in a `--data` file),
  `method: matrix`, `effective_number: true` and `clusters` (reversible lead decision).
- monotonicity, pearson_r alone and the TOST of a correlation are outside this feature (they belong to the experiment
  families that use them).
- Only synthetic and planted inputs are used; never registered inputs or out/r6-holdout.
