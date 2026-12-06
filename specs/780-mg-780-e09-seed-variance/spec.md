# Feature Specification: E09 seed variance

**Feature Branch**: `feat/mg-765-781-album-seq-exp`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-780 (R6-050), theme T12; kind experiment; cost offline. Runs the preregistered entry E09
(docs/lab/round6/experiments-r6.md#e09, entry sha256
`d570c5044c8182fb4dee4d935a769d1d780f9537d475fa36eda2a5743a07aa82`) unchanged. Informs paper reasons C13-R4 and C13-R1;
evidence weight check, so it moves no claim reason.

## Divergence note

Pre-built before MG-769 (schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through MG-786.
Specify..implement..converge run with tests on development fixtures only (a simulated studio CLI and a bounded dry run
of the real entry on a planted root with the slot's Release binaries; dry runs are never of record). The registered
run on the R6-230 evidence build, with its result.md, per-metric.json and manifest under
docs/lab/engineering/rounds/round6/results/E-09/, stays the one open task. MG-721 (statistics library validation) is
not on main when this is written: the analysis uses the existing stats.py functions `icc1` and `cluster_bootstrap_ci`
(the R6-127 ids `icc_oneway` and `cluster_bootstrap_ci`). E09 is a check, so the runner's method gate does not apply.

## Why

The paper (C13) compares songs and arms by metric values from one seed. If seed-to-seed variation of a metric is as
large as the difference between briefs, a single-seed comparison says little. E09 measures, for the composite score
and for every registered metric, how much of the variance lies between briefs rather than between seeds of one brief.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## Clarifications

### Session 2026-12-06

- Q: Which seeds? → A: (lead decision, reversible) the 20 seeds 20261203 + k for k = 0..19 (the 20261203 family),
  the same 20 seeds for every brief, listed in the result and manifest.
- Q: What is "the composite"? → A: the composite preference score of the shipped composite ranker
  (`studio lab rank --ranker composite`, R6-010) with its default objectives, read per brief and seed from a pool
  holding the 24 R6-004 plans compiled with that seed. The objectives used are listed in the result.
- Q: What are the 24 briefs? → A: the 24 frozen R6-004 songs (tests/fixtures/r6/main/songs/main-01..24.mgl), each the
  generator spec of its brief.
- Q: The frozen songs main-02 and main-03 share one interval sequence (+3 +2 -2 -3 -2 -2) and one onset pattern, and
  main-13 and main-15 share the motif G4 Bb4 Ab4 (research deviation log, research/paper 2f4ad7b85). Does that matter
  here? → A: E09 treats each song as its own brief (the entry's 24 briefs) for the primary. As a labelled sensitivity
  the composite ICC is also reported without main-03 and main-15 (one song of each related pair dropped), so a reader
  sees whether the related pairs move the estimate. The support predicate uses the primary only.
- Q: What does a metric whose value is unknown for some seeds do? → A: a brief-seed value that is null is missing; a
  metric's ICC is computed over the briefs with at least 2 known seeds and is reported with the count of known values;
  a metric with fewer than 2 such briefs, or with no variance at all, has ICC null with its reason. Missing values are
  never set to 0.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD, no product change.
- Q: Do the per-metric ICCs get intervals? → A: No (lead decision, reversible): the entry lists per-metric ICC and seed
  SD as secondaries without intervals, so each is a point estimate; only the composite primary carries the
  brief-cluster bootstrap interval. This keeps the run within minutes (124 metrics x 10,000 resamples is not needed).
- Q: How is a brief whose composite does not change with the seed reported? → A: the result counts the briefs whose 20
  composite values are all equal (seed-insensitive briefs) and lists them, because a high ICC then follows partly from
  engine construction; the count is descriptive and changes no outcome rule.
- Q: How long may one call run? → A: the runner's per-call timeout (300 s); a call over it is a timeout, excluded and
  listed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Seed versus brief variance of the composite (Priority: P1)

The agent runs E09 through the preregistered runner. For each of the 24 briefs and each of the 20 seeds the studio CLI
realises the plan and reports the composite score and every registered metric. The analysis reports the one-way
random-effects ICC(1) of the composite (the between-brief share of variance) with a brief-cluster bootstrap 95% interval
and evaluates the frozen support predicate `composite_icc >= 0.5`.

**Why this priority**: this is the entry's primary.

**Independent Test**: `research.r6_e09`.

**Acceptance Scenarios**:

1. **Given** composite scores that differ between briefs far more than between seeds, **When** the analysis runs,
   **Then** the composite ICC is at least 0.5 with its interval and the outcome is `support`.
2. **Given** composite scores dominated by seed noise, **When** the analysis runs, **Then** the ICC is below 0.5 and
   the outcome is `contrary` (the falsifier), reported like a supporting result.
3. **Given** a build whose catalog lacks the composite ranker command or the metrics command, **When** E09 runs,
   **Then** the outcome is `not_estimable` with the reason and a coverage table; nothing is contacted.

### User Story 2 - Per-metric ICC and seed SD (Priority: P2)

For every registered metric the analysis reports its ICC(1), its pooled within-brief (seed) standard deviation and its
count of known values, written as per-metric.json beside the result.

**Why this priority**: the entry's secondaries.

**Independent Test**: `research.r6_e09`.

**Acceptance Scenarios**:

1. **Given** a metric known for every brief and seed, **When** the analysis runs, **Then** its ICC and seed SD are
   reported.
2. **Given** a metric null for some brief-seed cells, **When** the analysis runs, **Then** those cells are missing (not
   0) and its known count is below 480; a metric with no variance has ICC null with the reason.

### Edge Cases

- A crash (exit code recorded) or a timeout of one call is a pre-declared technical failure: excluded, counted and
  listed; the cells it would give are not observed. When any composite cell is not observed the outcome is
  `not_estimable` with the coverage table.
- All 480 composite values equal (no variance at all): ICC undefined, outcome `not_estimable` with the reason.
- The related pairs (main-02/main-03, main-13/main-15) stay in the primary; the sensitivity without main-03 and
  main-15 is reported beside it and never replaces it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E09 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through
  studio CLI commands with JSON output.
- **FR-002**: Units: 24 briefs x 20 seeds (480 brief-seed cells), seeds 20261203 + k, k = 0..19, the same for every
  brief; repeats of a deterministic call are never extra units.
- **FR-003**: Primary: ICC(1) of the composite over the 24 briefs (one-way random effects, briefs as groups), with a
  brief-cluster percentile bootstrap 95% interval (10,000 resamples, seed 20261203).
- **FR-004**: Secondaries: per-metric ICC(1) and per-metric pooled seed SD (square root of the within-brief mean
  square), with known counts, as point estimates without intervals; the count and list of seed-insensitive briefs
  (all 20 composite values equal); and the labelled sensitivity of the composite ICC without main-03 and main-15.
- **FR-005**: Outcome: `support` when every composite cell is observed and the composite ICC >= 0.5; `contrary` when
  it is below 0.5; `not_estimable` when a composite cell is not observed or the ICC is undefined. No test, no p (check);
  the primary's `mde` is a `not_applicable` statement.
- **FR-006**: Only pre-declared technical failures are excluded; each is counted and listed in attempts.jsonl.
- **FR-007**: The per-metric table is written as per-metric.json beside the result.
- **FR-008**: No provider, no network, 0 USD; no product change.

### Key Entities

- **Cell**: brief, seed, composite score (or missing), metric values (id -> number or null).
- **E09 result**: outcome, primary (composite ICC, interval, n briefs, n seeds), secondaries (per-metric table summary,
  related-pair sensitivity), coverage.

## Success Criteria *(mandatory)*

- **SC-001**: Every one of the 480 brief-seed cells is observed or listed in the coverage table.
- **SC-002**: On planted data the analysis returns the expected outcome in 100% of the planted cases (high ICC ->
  support, seed-dominated -> contrary, missing command -> not_estimable, crash -> excluded and not_estimable).
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e09)$"` passes.

## Assumptions

- `studio lab rank --pool DIR --ranker composite --compile-seed S` (MG-720) compiles every .mgl of the pool with seed S
  and returns `ranking.order[]` with `id` and `score`; `studio metrics --input FILE --seeds S` returns `values` (metric
  id -> number or null). The analysis discovers both from the catalog and checks the adapter on the frozen build.
- Most R6-004 engines may be seed-insensitive (research note on E29); a high ICC then follows partly from that, and the
  result says so in its notes rather than changing the analysis.
