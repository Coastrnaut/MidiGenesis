# Feature Specification: Statistics library validation

**Feature Branch**: `feat/mg-721-741-stats-critique`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-721 (R6-127) Statistics library validation. Theme T23 (statistical honesty); informs
paper reasons C20-R3 and C13-R4 (moves no claim reason). Validate the one statistics package before any confirmatory
analysis uses it. The method list is exactly the 20 VALIDATED_METHODS ids of the Round 6 tables. Reference tests per
id (one reference file per id), plus the MG-705 power calculator and the MG-714 specification-curve labels; reference
values from published worked examples or from a separate closed-form enumeration script committed beside them, never
typed in by hand. One coverage simulation of the cluster bootstrap. A generated validated-methods file that the
experiment runner reads to refuse unvalidated methods and cluster bootstraps below the validated cluster count.
Offline, 0 USD. Named tests: governance.r6_stats_reference_values, governance.r6_stats_cluster_bootstrap_sim,
governance.r6_runner_refuses_unvalidated_method."

## Clarifications

### Session 2026-12-06

- Q: How is a method checked that returns both a closed-form estimate and a bootstrap interval (Spearman, Hodges-Lehmann, Mann-Whitney AUC)? → A: The estimate is checked in its own reference file at 1e-6; its interval rests on the percentile or cluster bootstrap, which is validated in those ids' files.
- Q: Which calls count toward the runner's cluster-count rule? → A: Every two-stage cluster bootstrap the package computes (`cluster_bootstrap_ci`, including when another method calls it with clusters), recorded where the resampling happens; whole-cluster resampling inside ICC(1) is part of `icc_oneway` and not counted.
- Q: What is "the smallest validated cluster count" when coverage is not monotone in k? → A: The smallest simulated k such that every cell at that k and at every larger simulated k reaches 0.93; `none` if no k qualifies.
- Q: What happens if no simulated k qualifies? → A: `cluster_bootstrap_ci` is written `failed` with `min_clusters: null`, so the runner refuses it and an entry falls back to its pre-named fallback (reversible lead default).
- Q: Which TOST is the `tost` id? → A: The paired-location TOST (one-sided Wilcoxon tests with the exact Hodges-Lehmann interval); the proportion TOSTs use Newcombe intervals and the correlation TOST uses Fisher z, none of which are validated ids.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every listed method is checked against reference values (Priority: P1)

The lead, before any confirmatory Round 6 analysis runs, wants proof that each of the 20 statistical methods the
experiment entries may name computes what it claims. Each method id has its own reference file holding inputs and
expected outputs taken from a published worked example or produced by a separate enumeration script that does not use
the statistics package. A test runs the package on every reference case and compares within tolerance.

**Why this priority**: the paper's statistical reasons (C20-R3, C13-R4) rest on these methods; an unchecked method
would make every result that uses it unsupported.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.r6_stats_reference_values$"` runs every
reference file and reports one line per method id with its case count and pass/fail.

**Acceptance Scenarios**:

1. **Given** the 20 reference files, **When** the reference test runs, **Then** every closed-form value matches
   within 1e-6 and every simulated or resampled value (bootstrap limit probabilities, Monte Carlo permutation p)
   within 0.01, and the test prints `r6_stats_reference_values: OK`.
2. **Given** a reference file whose expected value is altered by a planted error, **When** the reference check runs
   on that planted copy, **Then** that method is reported as failed and the generated methods file would mark it
   `failed` (self-test).
3. **Given** the enumeration script, **When** it is re-run, **Then** it reproduces the committed reference files
   byte for byte and it imports nothing from the statistics package (checked by the test).
4. **Given** the power calculator (MG-705) and the specification-curve labels (MG-714), **When** the reference test
   runs, **Then** their existing reference checks are re-run as part of validation and their status is recorded.

---

### User Story 2 - The cluster bootstrap's small-cluster coverage is known (Priority: P1)

The only open statistical question from Round 5 (D4: a Wilson interval over 80 cases that sit in 8 clusters) is how
many clusters the cluster bootstrap needs before its 95% interval covers the truth often enough. A seeded simulation
measures coverage for a proportion and for a paired location shift with 8, 12, 16 and 24 clusters at ICC 0.1 and 0.3,
and records the smallest cluster count at which coverage is at least 0.93 in every cell.

**Why this priority**: an analysis with too few clusters would report an interval narrower than the truth warrants;
the runner needs a validated minimum to refuse such analyses.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.r6_stats_cluster_bootstrap_sim$"`
re-runs a deterministic sample of replications from every cell and compares them with the committed simulation
record, and checks the summary (coverage, Monte Carlo SE, smallest validated k, Wilson flag) against the per-
replication record.

**Acceptance Scenarios**:

1. **Given** the committed simulation record (1,000 replications x 999 resamples per cell, seed 20261203), **When**
   the test re-runs the first replications of every cell, **Then** each re-run hit or miss equals the recorded one.
2. **Given** the record, **When** the summary is recomputed, **Then** coverage equals the share of hits, the Monte
   Carlo SE equals sqrt(c (1 - c) / 1000), and the smallest validated k is the smallest k such that its cells and
   the cells of every larger k (both statistics, both ICCs) all reach 0.93.
3. **Given** the D4 shape (80 cases in 8 clusters, ICC 0.3, proportion), **When** a case-level Wilson interval is
   computed on the same simulated data, **Then** its coverage is below 0.93 and it is flagged `miscalibrated`.

---

### User Story 3 - The runner refuses unvalidated methods (Priority: P1)

An experiment runner starting a confirmatory entry must be stopped before analysis when the entry names a method that
is not validated, and stopped after analysis when the analysis ran a cluster bootstrap with fewer clusters than the
validated minimum.

**Why this priority**: validation only matters if the runner enforces it; otherwise a method can be chosen after the
data are seen.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.r6_runner_refuses_unvalidated_method$"`
plants an entry in a temporary root holding the generated methods file and runs the runner.

**Acceptance Scenarios**:

1. **Given** the generated methods file and a planted confirmatory entry whose `methods` names an id not in the list
   (for example the sensitivity-only BCa interval), **When** the runner runs it, **Then** it exits 7 with
   `not_run: method_not_validated: <id>` and the analysis does not run.
2. **Given** a planted entry naming `cluster_bootstrap_ci` whose analysis bootstraps fewer clusters than the
   validated minimum, **When** the runner runs it, **Then** the result is `not_run` with reason
   `method_not_validated: cluster_bootstrap_ci below <k> clusters`.
3. **Given** the same entry with at least the validated number of clusters, **When** the runner runs it, **Then** the
   method gate passes.
4. **Given** the generated methods file, **When** its ids are compared with the package's VALIDATED_METHODS list,
   **Then** the two sets are equal.

### Edge Cases

- A method id whose reference test fails is written `failed`; the runner refuses it and, with `--use-fallback`, uses
  the entry's pre-named fallback only if that is validated (existing MG-666 behaviour).
- The methods file is absent or unreadable: every method is refused (existing behaviour kept).
- Exact binomial and Fisher tests at the boundary (k = 0, k = n, a table with a zero margin) return p = 1 where the
  observation is the most likely one and never a value above 1.
- Cohen's kappa with perfect expected agreement (both raters use one category) is undefined and reported as such, not
  divided by zero.
- Rule of three with n = 0 is undefined; with events > 0 it is not applicable and says so.
- A cluster-mean t test with fewer than 2 clusters or zero variance between cluster means is undefined.
- A simulation cell where a replication's bootstrap is undefined (every resample undefined) counts as a miss.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The statistics package MUST expose the list VALIDATED_METHODS of exactly these 20 ids: exact_mcnemar,
  exact_binomial, sign_test, wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci,
  cluster_bootstrap_ci, cluster_mean_t, holm, bh_fdr, wilson_ci, rule_of_three, spearman, kendall_tau_b, tost,
  mann_whitney_auc, permutation_test, fisher_exact, icc_oneway, cohen_kappa, each mapped to the package function that
  implements it.
- **FR-002**: The package MUST provide the methods missing today, each returning a result record: an exact binomial
  test of k successes in n against a registered rate (p two-sided, greater and less); a t test on cluster means
  against a null value (cluster count, mean, t, df, p two-sided, greater and less); the rule-of-three upper 95% bound
  3 / n for zero events in n; Fisher's exact test on a 2x2 table (p two-sided, greater and less, conditional on the
  margins); and Cohen's kappa for two raters over the same items (observed and expected agreement, kappa).
- **FR-003**: There MUST be one reference file per id under `tests/r6/stats/reference/` (`<id>.json`), each naming
  its source (published worked example with citation, or the enumeration script) and its tolerance class
  (closed form 1e-6, resampled 0.01).
- **FR-004**: Reference values not taken from a published example MUST be produced by `tests/r6/stats/
  stats_reference.py`, which uses only the Python standard library, imports nothing from `scripts/experiments`, and
  reproduces the committed files byte for byte.
- **FR-005**: For resampling methods (percentile and cluster bootstrap, Monte Carlo permutation), the reference MUST
  be the exact resampling distribution (all resamples enumerated for a small case), and the check MUST be that the
  exact probability mass below each reported limit is within 0.01 of the nominal tail.
- **FR-006**: `governance.r6_stats_reference_values` MUST run every reference file, the MG-705 power reference check
  and the MG-714 specification-curve label check, print one line per method id, and fail on any mismatch; a planted
  wrong reference value MUST be detected (self-test).
- **FR-007**: The simulation MUST cover a proportion and a paired location shift, k = 8, 12, 16, 24 clusters of 10
  units, ICC 0.1 and 0.3, 1,000 replications per cell, 999 resamples per interval, seed 20261203, run in at most 4
  worker processes; each replication's data seed and bootstrap seed are derived deterministically from the seed, the
  cell and the replication index.
- **FR-008**: The simulation record MUST hold, per cell, the per-replication hit string, coverage, Monte Carlo SE and
  the true value; and the smallest k at which every cell with that k reaches coverage 0.93 (or `none`).
- **FR-009**: The simulation MUST also compute a case-level Wilson interval on the D4 shape (k = 8, ICC 0.3,
  proportion) on the same data and flag it `miscalibrated` when its coverage is below 0.93.
- **FR-010**: `governance.r6_stats_cluster_bootstrap_sim` MUST re-run at least the first 20 replications of every
  cell and compare hits with the record, and recompute the summary from the per-replication record; it never runs the full
  simulation, and each of the three named tests finishes within its 900 s ctest timeout.
- **FR-011**: `python -I scripts/experiments/stats.py validate` MUST write `scripts/experiments/validated_methods.json`
  with exactly one row per VALIDATED_METHODS id (`status` `validated` or `failed`, reference file, case count), and the
  cluster bootstrap row MUST carry `min_clusters`; the file MUST be generated only by that command (the test
  regenerates it and compares byte for byte). With `--simulate` the command re-runs the full simulation; without it,
  it reads the committed simulation record.
- **FR-012**: The runner MUST refuse, before analysis, an entry whose `methods` (or a used fallback) names an id that
  is absent or not `validated` (`not_run: method_not_validated: <id>`; existing MG-666 behaviour), and MUST refuse,
  after analysis, a run whose analysis computed a two-stage cluster bootstrap (directly or inside another method)
  over fewer clusters than `min_clusters`
  (`not_run: method_not_validated: cluster_bootstrap_ci below <k> clusters`).
- **FR-013**: Package functions not in the list (BCa, Newcombe intervals, Fisher-z TOST, participation ratio) MUST
  NOT appear in the methods file; an entry naming them is refused like any unlisted id.
- **FR-014**: Everything runs offline with zero outbound connections and spends 0 USD.
- **FR-015**: Each named test writes its self-test evidence under `.autonomy/evidence/MG-721/`
  (`stats-validation.json` for the reference part, `cluster-bootstrap-coverage.json` for the simulation part,
  `runner-refusal.json` for the runner test).

### Key Entities

- **Method id**: one of the 20 VALIDATED_METHODS names, mapped to a package function.
- **Reference file**: per id; cases (inputs, expected outputs), source, tolerance.
- **Simulation record**: per (statistic, k, ICC) cell: hits, coverage, MC SE; smallest validated k; Wilson flag.
- **Validated methods file**: generated; per id status, evidence and, for the cluster bootstrap, `min_clusters`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 20 of 20 method ids pass their reference checks within tolerance.
- **SC-002**: The methods file's id set equals the VALIDATED_METHODS list (0 missing, 0 extra).
- **SC-003**: The simulation record reports coverage and Monte Carlo SE for all 16 cells and one smallest validated
  cluster count (or `none`).
- **SC-004**: The planted case-level Wilson on the D4 shape is flagged miscalibrated (coverage below 0.93).
- **SC-005**: A planted entry with an unlisted id and a planted below-minimum cluster bootstrap are each refused as
  `not_run: method_not_validated`; the above-minimum control passes the gate.
- **SC-006**: The three named tests pass:
  `ctest --preset windows-msvc-release -R "^(governance\.r6_stats_reference_values|governance\.r6_stats_cluster_bootstrap_sim|governance\.r6_runner_refuses_unvalidated_method)"`.

## Assumptions

- Cluster size 10 for every simulated cluster (the D4 shape is 80 cases in 8 clusters).
- The simulated proportion has true rate 0.3 (beta-binomial clusters, ICC = 1 / (a + b + 1)); the paired shift has
  true mean 0.5 with normal cluster effects of variance ICC and unit errors of variance 1 - ICC.
- `bh_fdr` maps to the package's `bh`, `icc_oneway` to `icc1`, `mann_whitney_auc` to `auc_mann_whitney`,
  `wilson_ci` to `wilson`, `exact_mcnemar` to `mcnemar_exact`, `wilcoxon_signed_rank_exact` to
  `wilcoxon_signed_rank`.
- The full simulation takes tens of minutes in pure Python; it runs once to produce the committed record, and the
  ctest re-runs a deterministic sample only.
- Python test files live under `tests/r6/stats/` and `tests/r6/runner/`, folders the no-Python-tooling check allows.
