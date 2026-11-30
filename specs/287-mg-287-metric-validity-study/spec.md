# Feature Specification: MG-287 Metric validity study

**Feature Branch**: `worktree-agent-ace1233ba474d8409` (spec directory `287-mg-287-metric-validity-study`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-287 Metric validity study: Compare metric correlations against human judgments, inter-rater reliability, rank stability and gaming sensitivity. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Report uncertainty and failure cases; no invented subjective evidence. Use existing MidiGenesis code and preserve historical gates."

**Run context**: no human rating exists (the MG-285 study is owner-blocked). The parts that need humans
(metric-versus-human correlation, inter-rater reliability) are delivered as verified tooling and marked blocked. The
parts that can be studied without humans (invariance, known-groups contrasts on constructed fixtures, gaming
sensitivity, rank stability of the MG-286 benchmark) are run on original constructed material and reported with
uncertainty and failures. Nothing here is subjective evidence.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. Genuine blocker: human ratings (owner-run MG-285).

- Q: When does a known-groups contrast pass? → A: expected direction (stated before the run) in at least 70% of the pieces with known values on both sides, exact Wilcoxon p <= 0.05 and rank-biserial r of the expected sign; fewer than 6 non-zero pairs = inconclusive; otherwise fail. Failures are reported, not tuned away.
- Q: What are the invariance expectations? → A: tempo x 1.3 (MG-273 sweep step 3): all studied metrics invariant (|change| <= 1e-9). Velocity x 0.82 (step 3): all invariant except rhythm.accent_alignment, which may change by at most 0.05 (uniform scaling keeps accents but rounding and clamping can move ties). Observed changes are reported for every metric.
- Q: How is gaming sensitivity measured and flagged? → A: uniform random-mutation search (MG-281 baseline) maximising one metric alone, 40 proposals, seeds fixed, on six calibration-split reference pieces (two per style). Flag "gameable" when the mean target gain is >= 0.10 while the mean change of the other studied metrics is <= -0.02; "inflatable" when the gain is >= 0.10 without that decline; "resistant" otherwise.
- Q: How is rank stability defined? → A: from the committed MG-286 report, per outcome: arms with values, (prompt) cases complete for all those arms; per seed the arm means are ranked; mean Kendall tau-b over seed pairs; and the share of 1000 prompt-bootstrap resamples (seed 20261130) that reproduce the full-data ranking. Fewer than 2 arms = not run.
- Q: Which settings apply to metric-versus-human correlation? → A: rater mean per stimulus (v2 rule); Spearman rho and Kendall tau-b; percentile bootstrap over stimuli, 2000 resamples, seed 20261130; p for rho from 2000 seeded permutations; Holm across studied metrics per scale; minimum 3 stimuli; constant inputs give "undefined".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Correlate metrics with human ratings once they exist (Priority: P1)

After the owner-run study, the owner computes, for each studied metric and each human scale, Spearman and Kendall
tau-b correlations between metric values and rater-combined ratings per stimulus, with bootstrap intervals and a
correction across metrics, plus inter-rater reliability (Krippendorff alpha, interval and ordinal) per scale.

**Why this priority**: the core question of the feature; it must be ready and correct before data arrive.

**Independent Test**: on synthetic data where ratings are a known monotone function of a metric plus noise, the
correlation is recovered with the expected sign; on independent synthetic data the interval covers 0 in most
replications; reliability is 1 for identical raters and near 0 for independent raters; all statistics match an
independent reference implementation; every synthetic report says it is not human evidence.

**Acceptance Scenarios**:

1. **Given** synthetic ratings that rise with a metric, **When** the correlation runs, **Then** rho > 0 with an
   interval excluding 0, and the report is labelled "synthetic-test: not human evidence".
2. **Given** owner-run ratings are absent, **When** the validity report is produced, **Then** the human sections say
   "blocked: no human ratings" with no numbers.

---

### User Story 2 - Validity evidence available without humans (Priority: P1)

The owner gets a report on the studied metrics (the preregistered outcomes O1..O5 and the critique-fitness metrics):

- **Invariance**: values under tempo change and velocity scaling compared with stated expectations (which metrics
  should not move).
- **Known groups**: each constructed reference piece against a seeded degraded copy (melody pitches shuffled within
  the track); the expected direction per metric is stated before running; the share of pieces in the expected
  direction and a paired test are reported, including metrics that fail.
- **Gaming sensitivity**: a random-mutation search that maximises one metric alone with a fixed budget; the target
  gain and the change of the other studied metrics are reported.
- **Rank stability**: for the MG-286 benchmark, the ranking of the offline arms by each outcome is compared across
  seeds and across bootstrap resamples of prompts.

**Why this priority**: the only validity evidence possible without participants; it exposes failure cases.

**Independent Test**: the report is deterministic, lists expectations before results, and counts failures.

**Acceptance Scenarios**:

1. **Given** the constructed reference set, **When** the known-groups check runs, **Then** each metric has n,
   share in expected direction, Wilcoxon p and rank-biserial r with interval, and a pass/fail against the stated rule.
2. **Given** a metric that a single-metric search inflates while other metrics fall, **When** the gaming probe runs,
   **Then** the metric is flagged as gameable.

### Edge Cases

- Constant metric or constant ratings: correlation undefined, reported as such (never 0 by default).
- Unknown metric values: pairs excluded and counted.
- Fewer than 3 stimuli: correlation refused.
- Reliability with missing ratings (incomplete design): pairable values only; units with fewer than 2 ratings dropped.
- Degradation that leaves a piece unchanged: pair counted as zero difference.
- MG-286 report missing or malformed: rank stability reported as not run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Spearman rho (mid-ranks) and Kendall tau-b MUST be computed for paired values, with percentile
  bootstrap intervals (seeded) and undefined results reported explicitly.
- **FR-002**: Krippendorff alpha MUST be computed for interval and ordinal data from a raters x units matrix with
  missing values.
- **FR-003**: Metric-versus-human analysis MUST take MG-285 rating data and per-stimulus metric values, combine raters
  by the v2 rule, correct across metrics (Holm) per scale, and label provenance; synthetic data are never human
  evidence.
- **FR-004**: Invariance, known-groups, gaming and rank-stability checks MUST run on original constructed or
  project-generated material only and state expectations before results.
- **FR-005**: Every check MUST report uncertainty (intervals or counts) and list failures explicitly.
- **FR-006**: The human-dependent parts MUST be reported as blocked while no owner-run ratings exist.
- **FR-007**: The validity report MUST be deterministic and reproducible by a tool, and checked by a test.
- **FR-008**: Qt-free, offline; no human data invented; no holdout read.

### Key Entities

- **Correlation result**: metric, scale, n, excluded, rho, tau-b, intervals, p (Holm), defined flag.
- **Reliability result**: scale, level (interval/ordinal), units, raters, pairable values, alpha.
- **Check result**: check, metric, expectation, observed, n, uncertainty, pass/fail, note.
- **Validity report**: provenance, human status, checks, failures, limitations.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Correlation and reliability statistics match an independent reference implementation within 1e-9 on
  at least 50 constructed cases.
- **SC-002**: On synthetic data with a true monotone relation the correlation is positive with an interval excluding
  0 in at least 95% of 100 replications; with independent data the interval contains 0 in at least 85%.
- **SC-003**: The no-human validity report covers all studied metrics for every check, with failures counted.
- **SC-004**: Repeated report generation is byte-identical.
- **SC-005**: Zero human ratings are reported; human sections are marked blocked.

## Assumptions

- Studied metrics: O1..O5 of preregistration v1 and the four conformance metrics of the critique fitness.
- The constructed reference set is the MG-273 synthetic calibration set (36 original pieces, three styles).
- Known-groups degradation = seeded shuffle of the pitches of the lead/melody track (rhythm kept); expected
  directions are stated per metric before the run and may legitimately fail.
- Interpretations use register entries S040 (Krippendorff alpha), S117 Spearman, S118 Kendall, S119 Cronbach and
  Meehl (construct validity, known-groups reasoning), S115 Efron (bootstrap).
